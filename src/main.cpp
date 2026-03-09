#include "engine/backtest_engine.hpp"
#include "report/stats.hpp"
#include "validation/walk_forward.hpp"
#include "data/csv_loader.hpp"
#include <toml.hpp>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "dummy_ma_strategy.hpp"

static void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " --config <config.toml> [--walk-forward] [--optimize]\n";
}

static std::shared_ptr<StrategyBase> make_strategy(const toml::table& cfg) {
    auto name = cfg["strategy"]["name"].value_or<std::string>("dummy_ma");
    if (name == "dummy_ma") {
        int fast = cfg["strategy"]["fast_period"].value_or(10);
        int slow = cfg["strategy"]["slow_period"].value_or(30);
        double lot = cfg["strategy"]["lot"].value_or(0.1);
        return std::make_shared<DummyMAStrategy>(fast, slow, lot);
    }
    throw std::runtime_error("Unknown strategy: " + name);
}

static BacktestConfig parse_config(const toml::table& cfg) {
    BacktestConfig bc;
    bc.symbol          = cfg["backtest"]["symbol"].value_or<std::string>("EURUSD");
    bc.timeframe       = cfg["backtest"]["timeframe"].value_or<std::string>("H1");
    bc.data_path       = cfg["backtest"]["data_path"].value_or<std::string>("");
    bc.initial_balance = cfg["backtest"]["initial_balance"].value_or(10000.0);
    bc.output_path     = cfg["backtest"]["output_path"].value_or<std::string>("reports/result.json");

    bc.broker_config.spread_pips        = cfg["broker"]["spread_pips"].value_or(1.5);
    bc.broker_config.slippage_pips      = cfg["broker"]["slippage_pips"].value_or(0.5);
    bc.broker_config.commission_per_lot = cfg["broker"]["commission_per_lot"].value_or(7.0);
    bc.broker_config.pip_value          = cfg["broker"]["pip_value"].value_or(10.0);
    bc.broker_config.leverage           = cfg["broker"]["leverage"].value_or(100.0);
    bc.broker_config.initial_balance    = bc.initial_balance;

    return bc;
}

int main(int argc, char* argv[]) {
    std::string config_path;
    bool do_walk_forward = false;
    bool do_optimize     = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--config" && i + 1 < argc) {
            config_path = argv[++i];
        } else if (arg == "--walk-forward") {
            do_walk_forward = true;
        } else if (arg == "--optimize") {
            do_optimize = true;
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        }
    }

    if (config_path.empty()) {
        print_usage(argv[0]);
        return 1;
    }

    toml::table cfg;
    try {
        cfg = toml::parse_file(config_path);
    } catch (const toml::parse_error& e) {
        std::cerr << "Config parse error: " << e.description() << "\n";
        return 1;
    }

    BacktestConfig bc = parse_config(cfg);

    // output ディレクトリを作成
    if (!bc.output_path.empty()) {
        std::filesystem::create_directories(
            std::filesystem::path(bc.output_path).parent_path());
    }

    if (do_optimize) {
        // グリッドサーチ
        std::vector<int> fast_periods;
        std::vector<int> slow_periods;

        if (auto arr = cfg["optimize"]["fast_period"].as_array()) {
            for (const auto& v : *arr)
                fast_periods.push_back(v.value_or(10));
        } else {
            fast_periods = {10};
        }
        if (auto arr = cfg["optimize"]["slow_period"].as_array()) {
            for (const auto& v : *arr)
                slow_periods.push_back(v.value_or(30));
        } else {
            slow_periods = {30};
        }
        double lot = cfg["strategy"]["lot"].value_or(0.1);

        std::vector<std::pair<std::shared_ptr<StrategyBase>, BacktestConfig>> tasks;
        for (int fp : fast_periods) {
            for (int sp : slow_periods) {
                if (fp >= sp) continue;
                auto s = std::make_shared<DummyMAStrategy>(fp, sp, lot);
                BacktestConfig c = bc;
                c.output_path = "";
                tasks.push_back({s, c});
            }
        }

        BacktestEngine engine;
        auto results = engine.run_parallel(tasks);

        double best_profit = -1e18;
        for (size_t i = 0; i < results.size(); ++i) {
            const auto& r = results[i];
            std::cout << "fast=" << fast_periods[i / slow_periods.size()]
                      << " slow=" << slow_periods[i % slow_periods.size()]
                      << " net_profit=" << r.stats.net_profit
                      << " win_rate=" << r.stats.win_rate << "\n";
            if (r.stats.net_profit > best_profit) {
                best_profit = r.stats.net_profit;
            }
        }
        std::cout << "Best profit: " << best_profit << "\n";
        return 0;
    }

    auto strategy = make_strategy(cfg);

    if (do_walk_forward) {
        auto bars = load_bars(bc.data_path, bc.symbol, bc.timeframe);
        WalkForwardConfig wfc;
        wfc.train_ratio = cfg["walk_forward"]["train_ratio"].value_or(0.7);
        wfc.n_splits    = cfg["walk_forward"]["n_splits"].value_or(5);

        double lot = cfg["strategy"]["lot"].value_or(0.1);
        int fast   = cfg["strategy"]["fast_period"].value_or(10);
        int slow   = cfg["strategy"]["slow_period"].value_or(30);

        auto wf_result = run_walk_forward(bars, wfc, bc, [fast, slow, lot]() {
            return std::make_shared<DummyMAStrategy>(fast, slow, lot);
        });

        // 通常バックテストも実行してレポートに WF 結果を埋め込む
        BacktestEngine engine;
        auto report = engine.run(*strategy, bc);
        report.walk_forward = wf_result.periods;
        if (!bc.output_path.empty()) {
            save_json(report, bc.output_path);
        }

        std::cout << "Walk-forward splits: " << wf_result.periods.size() << "\n";
        for (size_t i = 0; i < wf_result.periods.size(); ++i) {
            const auto& p = wf_result.periods[i];
            std::cout << "Period " << (i + 1)
                      << " net_profit=" << p.test_net_profit
                      << " win_rate=" << p.test_win_rate << "\n";
        }
    } else {
        BacktestEngine engine;
        auto report = engine.run(*strategy, bc);
        std::cout << "net_profit=" << report.stats.net_profit
                  << " total_trades=" << report.stats.total_trades
                  << " win_rate=" << report.stats.win_rate << "\n";
    }

    return 0;
}
