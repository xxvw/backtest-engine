#include "validation/walk_forward.hpp"
#include "engine/backtest_engine.hpp"
#include "report/stats.hpp"
#include <iomanip>
#include <sstream>

static std::string ts_to_iso(int64_t ts_ms) {
    time_t t = static_cast<time_t>(ts_ms / 1000);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

WalkForwardResult run_walk_forward(const std::vector<Bar>& bars,
                                   const WalkForwardConfig& wf_config,
                                   const BacktestConfig& base_config,
                                   StrategyFactory strategy_factory) {
    WalkForwardResult result;
    if (bars.empty() || wf_config.n_splits <= 0) return result;

    size_t total     = bars.size();
    size_t fold_size = total / static_cast<size_t>(wf_config.n_splits);

    for (int split = 0; split < wf_config.n_splits; ++split) {
        size_t fold_start = static_cast<size_t>(split) * fold_size;
        size_t fold_end   = (split + 1 == wf_config.n_splits) ? total : fold_start + fold_size;

        size_t train_len = static_cast<size_t>(
            static_cast<double>(fold_end - fold_start) * wf_config.train_ratio);
        size_t train_start_idx = fold_start;
        size_t train_end_idx   = fold_start + train_len;
        size_t test_start_idx  = train_end_idx;
        size_t test_end_idx    = fold_end;

        if (test_start_idx >= test_end_idx) continue;

        // テスト期間のバーだけ使ってバックテスト実行
        std::vector<Bar> test_bars(bars.begin() + static_cast<ptrdiff_t>(test_start_idx),
                                   bars.begin() + static_cast<ptrdiff_t>(test_end_idx));

        BacktestConfig cfg = base_config;
        cfg.output_path = "";  // WF中は個別出力しない

        // 一時ファイルなしでメモリ内でバックテスト
        BrokerSimulator broker(cfg.broker_config);
        auto strategy = strategy_factory();
        std::vector<EquityPoint> equity_curve;

        for (const auto& bar : test_bars) {
            broker.current_timestamp = bar.timestamp;
            broker.check_sl_tp(bar);
            strategy->on_bar(bar, broker);
            equity_curve.push_back({bar.timestamp, broker.get_equity()});
        }

        // 残ポジションをクローズ
        if (!test_bars.empty()) {
            double last_price = test_bars.back().close;
            auto open_orders = broker.get_open_orders();
            for (const auto& o : open_orders) {
                broker.close_order(o.id, last_price);
            }
        }

        const auto& closed = broker.get_closed_orders();
        Stats st = calculate_stats(closed, equity_curve, cfg.initial_balance);

        WalkForwardPeriodResult period;
        period.train_start     = ts_to_iso(bars[train_start_idx].timestamp);
        period.train_end       = ts_to_iso(bars[train_end_idx > 0 ? train_end_idx - 1 : 0].timestamp);
        period.test_start      = ts_to_iso(test_bars.front().timestamp);
        period.test_end        = ts_to_iso(test_bars.back().timestamp);
        period.test_net_profit = st.net_profit;
        period.test_win_rate   = st.win_rate;
        period.test_profit_factor = st.profit_factor;
        period.test_max_drawdown  = st.max_drawdown;

        result.periods.push_back(period);
    }

    return result;
}
