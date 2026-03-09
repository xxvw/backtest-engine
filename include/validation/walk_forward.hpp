#pragma once

#include "core/bar.hpp"
#include "engine/backtest_engine.hpp"
#include "report/stats.hpp"
#include "strategy/strategy_base.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct WalkForwardConfig {
    double train_ratio = 0.7;
    int n_splits       = 5;
};

struct WalkForwardResult {
    std::vector<WalkForwardPeriodResult> periods;
};

using StrategyFactory = std::function<std::shared_ptr<StrategyBase>()>;

WalkForwardResult run_walk_forward(const std::vector<Bar>& bars,
                                   const WalkForwardConfig& wf_config,
                                   const BacktestConfig& base_config,
                                   StrategyFactory strategy_factory);
