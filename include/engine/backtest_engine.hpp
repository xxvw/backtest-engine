#pragma once

#include "backtest_config.hpp"
#include "report/stats.hpp"
#include "strategy/strategy_base.hpp"
#include "thread_pool.hpp"
#include <memory>
#include <string>
#include <vector>

class BacktestEngine {
public:
    BacktestEngine() = default;

    ReportData run(StrategyBase& strategy, const BacktestConfig& config);

    std::vector<ReportData> run_parallel(
        const std::vector<std::pair<std::shared_ptr<StrategyBase>,
                                   BacktestConfig>>& strategies_configs);

private:
    ReportData run_single(StrategyBase& strategy,
                          const BacktestConfig& config);
};
