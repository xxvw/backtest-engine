//
// test_perf.cpp — ベンチマーク計測
//
// GoogleTest の DISABLED_ プレフィックスを使って通常テストとは分離。
// 実行するには:
//   ./build/tests/backtest_perf --gtest_also_run_disabled_tests
//
#include <gtest/gtest.h>

#include "core/bar.hpp"
#include "core/bar_store.hpp"
#include "data/csv_loader.hpp"
#include "data/fast_csv_loader.hpp"
#include "engine/ring_buffer.hpp"
#include "engine/simd_broker.hpp"
#include "broker/simulator.hpp"
#include "dummy_ma_strategy.hpp"
#include "engine/backtest_engine.hpp"
#include "engine/backtest_config.hpp"

#include <chrono>
#include <cstdio>
#include <deque>
#include <random>
#include <vector>

using Clock = std::chrono::high_resolution_clock;

// 経過時間をマイクロ秒で返す
template<typename F>
static double bench_us(F&& f) {
    auto t0 = Clock::now();
    f();
    auto t1 = Clock::now();
    return std::chrono::duration<double, std::micro>(t1 - t0).count();
}

// ===========================================================================
// ダミーデータ生成
// ===========================================================================
static std::vector<Bar> make_bars(std::size_t n, double start_price = 1.1) {
    std::mt19937_64 rng(42);
    std::normal_distribution<double> dist(0.0, 0.001);
    std::vector<Bar> bars(n);
    double price = start_price;
    int64_t ts = 1704067200000LL;
    for (std::size_t i = 0; i < n; ++i) {
        double change = dist(rng);
        bars[i].timestamp = ts + static_cast<int64_t>(i) * 3600000LL;
        bars[i].open   = price;
        bars[i].close  = price + change;
        bars[i].high   = std::max(bars[i].open, bars[i].close) + std::abs(dist(rng) * 0.5);
        bars[i].low    = std::min(bars[i].open, bars[i].close) - std::abs(dist(rng) * 0.5);
        bars[i].volume = 1000.0;
        bars[i].symbol = "EURUSD";
        bars[i].timeframe = "H1";
        price = bars[i].close;
    }
    return bars;
}

// ===========================================================================
// 1. RingBuffer vs deque MA計算ベンチマーク
// ===========================================================================
TEST(DISABLED_Perf, MA_RingBuffer_vs_Deque) {
    constexpr int FAST = 10, SLOW = 50;
    const std::size_t N = 500000;
    auto bars = make_bars(N);

    // --- deque版 ---
    double deque_result = 0.0;
    double deque_us = bench_us([&] {
        std::deque<double> dq;
        for (const auto& b : bars) {
            dq.push_back(b.close);
            if ((int)dq.size() > SLOW * 2) dq.pop_front();
            if ((int)dq.size() >= SLOW) {
                double s = 0;
                auto it = dq.end();
                for (int i = 0; i < SLOW; ++i) { --it; s += *it; }
                deque_result += s / SLOW;
            }
        }
    });

    // --- RingBuffer版 ---
    double ring_result = 0.0;
    double ring_us = bench_us([&] {
        DualSmaEngine<200> sma(FAST, SLOW);
        for (const auto& b : bars) {
            sma.push_with_prev(b.close);
            if (sma.ready()) ring_result += sma.slow_sma();
        }
    });

    printf("\n[MA Benchmark] N=%zu\n", N);
    printf("  deque:      %8.1f us  (result=%.2f)\n", deque_us, deque_result);
    printf("  RingBuffer: %8.1f us  (result=%.2f)\n", ring_us, ring_result);
    printf("  Speedup:    %.2fx\n", deque_us / ring_us);
    EXPECT_GT(deque_us / ring_us, 1.5);  // 最低1.5倍以上
}

// ===========================================================================
// 2. mmap CSVローダー vs std::ifstream ベンチマーク
// ===========================================================================
TEST(DISABLED_Perf, CSV_Fast_vs_Stdio) {
    const std::string path = "data/EURUSD_H1.csv";

    // ファイルが存在しなければスキップ
    {
        FILE* f = fopen(path.c_str(), "r");
        if (!f) { GTEST_SKIP() << "data/EURUSD_H1.csv not found"; }
        fclose(f);
    }

    std::size_t stdio_count = 0, fast_count = 0;

    double stdio_us = bench_us([&] {
        auto bars = load_bars(path, "EURUSD", "H1");
        stdio_count = bars.size();
    });

    double fast_us = bench_us([&] {
        auto store = fast_load_bar_store(path, "EURUSD", "H1");
        fast_count = store.size();
    });

    EXPECT_EQ(stdio_count, fast_count);
    printf("\n[CSV Benchmark] bars=%zu\n", stdio_count);
    printf("  stdio/stod:  %8.1f us\n", stdio_us);
    printf("  mmap/fast:   %8.1f us\n", fast_us);
    printf("  Speedup:     %.2fx\n", stdio_us / fast_us);
    EXPECT_GT(stdio_us / fast_us, 1.5);
}

// ===========================================================================
// 3. SIMD SL/TP vs スカラー ベンチマーク
// ===========================================================================
TEST(DISABLED_Perf, SlTp_Simd_vs_Scalar) {
    // 100ポジションをシミュレート
    const std::size_t N_POS = 100;
    const std::size_t N_BARS = 100000;

    std::mt19937_64 rng(99);
    std::uniform_real_distribution<double> price_dist(1.08, 1.12);

    std::vector<Order> orders(N_POS);
    for (std::size_t i = 0; i < N_POS; ++i) {
        orders[i].id   = static_cast<int64_t>(i + 1);
        orders[i].side = (i % 2 == 0) ? OrderSide::BUY : OrderSide::SELL;
        double p = price_dist(rng);
        orders[i].open_price = p;
        orders[i].sl = (orders[i].side == OrderSide::BUY) ? p - 0.002 : p + 0.002;
        orders[i].tp = (orders[i].side == OrderSide::BUY) ? p + 0.004 : p - 0.004;
        orders[i].status = OrderStatus::OPEN;
    }

    auto bars = make_bars(N_BARS, 1.10);
    std::size_t simd_hits = 0, scalar_hits = 0;

    double simd_us = bench_us([&] {
        for (const auto& b : bars) {
            auto res = simd_check_sl_tp(orders, b.high, b.low);
            simd_hits += res.size();
        }
    });

    double scalar_us = bench_us([&] {
        for (const auto& b : bars) {
            for (const auto& o : orders) {
                if (o.side == OrderSide::BUY) {
                    if (o.sl > 0.0 && b.low <= o.sl) ++scalar_hits;
                    else if (o.tp > 0.0 && b.high >= o.tp) ++scalar_hits;
                } else {
                    if (o.sl > 0.0 && b.high >= o.sl) ++scalar_hits;
                    else if (o.tp > 0.0 && b.low <= o.tp) ++scalar_hits;
                }
            }
        }
    });

    EXPECT_EQ(simd_hits, scalar_hits);
    printf("\n[SL/TP Benchmark] positions=%zu, bars=%zu\n", N_POS, N_BARS);
    printf("  scalar: %8.1f us  (hits=%zu)\n", scalar_us, scalar_hits);
    printf("  simd:   %8.1f us  (hits=%zu)\n", simd_us, simd_hits);
    printf("  Speedup: %.2fx\n", scalar_us / simd_us);
}

// ===========================================================================
// 4. フルバックテスト スループットベンチマーク
// ===========================================================================
TEST(DISABLED_Perf, FullBacktest_Throughput) {
    const std::string path = "data/EURUSD_H1.csv";
    {
        FILE* f = fopen(path.c_str(), "r");
        if (!f) { GTEST_SKIP() << "data/EURUSD_H1.csv not found"; }
        fclose(f);
    }

    BrokerConfig bc;
    bc.spread_pips        = 1.5;
    bc.slippage_pips      = 0.5;
    bc.commission_per_lot = 7.0;
    bc.pip_value          = 10.0;
    bc.leverage           = 100.0;
    bc.initial_balance    = 10000.0;

    BacktestConfig cfg;
    cfg.symbol          = "EURUSD";
    cfg.timeframe       = "H1";
    cfg.data_path       = path;
    cfg.initial_balance = 10000.0;
    cfg.broker_config   = bc;
    cfg.output_path     = "";

    DummyMAStrategy strategy(10, 30, 0.1);
    BacktestEngine engine;

    double elapsed_us = bench_us([&] {
        engine.run(strategy, cfg);
    });

    // bar数を取得
    auto store = fast_load_bar_store(path, "EURUSD", "H1");
    const double bars_per_sec = store.size() / (elapsed_us * 1e-6);

    printf("\n[Full Backtest Throughput]\n");
    printf("  bars:      %zu\n", store.size());
    printf("  elapsed:   %.1f us (%.3f ms)\n", elapsed_us, elapsed_us / 1000.0);
    printf("  bars/sec:  %.0f\n", bars_per_sec);
    printf("  bars/sec:  %.2f M bars/sec\n", bars_per_sec / 1e6);

    // 最低でも 100万 bars/sec を期待
    EXPECT_GT(bars_per_sec, 1e6);
}
