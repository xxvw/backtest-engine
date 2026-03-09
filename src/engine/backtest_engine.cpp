#include "engine/backtest_engine.hpp"
#include "data/csv_loader.hpp"
#include "data/fast_csv_loader.hpp"
#include "core/bar_store.hpp"
#include "report/stats.hpp"
#include <algorithm>
#include <chrono>
#include <random>
#include <sstream>
#include <thread>

static std::string generate_run_id() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    std::mt19937_64 rng(static_cast<uint64_t>(now));
    std::uniform_int_distribution<uint64_t> dist;
    std::ostringstream ss;
    ss << std::hex << dist(rng) << dist(rng);
    return ss.str().substr(0, 32);
}

ReportData BacktestEngine::run(StrategyBase& strategy,
                               const BacktestConfig& config) {
    return run_single(strategy, config);
}

ReportData BacktestEngine::run_single(StrategyBase& strategy,
                                      const BacktestConfig& config) {
    // mmap高速CSVローダーでSoAとして読み込む
    BarStore store = fast_load_bar_store(config.data_path, config.symbol, config.timeframe);

    BrokerSimulator broker(config.broker_config);
    broker.current_symbol = config.symbol;
    std::vector<EquityPoint> equity_curve;
    equity_curve.reserve(store.size());

    const std::size_t n = store.size();
    for (std::size_t i = 0; i < n; ++i) {
        // SoAから一時Barを構築（インライン展開される）
        Bar bar;
        bar.timestamp = store.timestamp[i];
        bar.open      = store.open[i];
        bar.high      = store.high[i];
        bar.low       = store.low[i];
        bar.close     = store.close[i];
        bar.volume    = store.volume[i];
        bar.symbol    = store.symbol;
        bar.timeframe = store.timeframe;

        broker.current_timestamp = bar.timestamp;
        broker.check_sl_tp(bar);
        strategy.on_bar(bar, broker);
        equity_curve.push_back({bar.timestamp, broker.get_equity()});
    }

    // 残オープンポジションをクローズ
    if (!store.empty()) {
        double last_price = store.close.back();
        auto open_orders = broker.get_open_orders();
        for (const auto& o : open_orders) {
            broker.close_order(o.id, last_price);
        }
    }

    const auto& closed = broker.get_closed_orders();
    ReportData report;
    report.run_id = generate_run_id();
    report.config = &config;
    report.stats  = calculate_stats(closed, equity_curve, config.initial_balance);
    report.equity_curve = equity_curve;

    for (const auto& o : closed) {
        report.trades.push_back(order_to_trade_record(o));
    }

    if (!config.output_path.empty()) {
        save_json(report, config.output_path);
    }

    return report;
}

std::vector<ReportData> BacktestEngine::run_parallel(
    const std::vector<std::pair<std::shared_ptr<StrategyBase>,
                                BacktestConfig>>& strategies_configs) {
    size_t n = strategies_configs.size();
    if (n == 0) return {};
    size_t hw = static_cast<size_t>(std::thread::hardware_concurrency());
    size_t num_threads = std::max(size_t{1}, std::min(n, hw > 0 ? hw : size_t{4}));
    ThreadPool pool(num_threads);

    std::vector<std::future<ReportData>> futures;
    futures.reserve(n);

    for (const auto& [strat, cfg] : strategies_configs) {
        futures.push_back(pool.submit([this, s = strat, c = cfg]() mutable {
            return run_single(*s, c);
        }));
    }

    std::vector<ReportData> results;
    results.reserve(n);
    for (auto& f : futures) {
        results.push_back(f.get());
    }
    return results;
}
