#pragma once

#include "core/order.hpp"
#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

struct TradeRecord {
    int64_t id;
    std::string symbol;
    std::string side;
    double lot;
    double open_price;
    double close_price;
    double pnl;
    double pips;
    int64_t open_time;
    int64_t close_time;
};

struct EquityPoint {
    int64_t timestamp;
    double equity;
};

struct Stats {
    int total_trades              = 0;
    int winning_trades            = 0;
    double win_rate               = 0.0;
    double profit_factor          = 0.0;
    double max_drawdown           = 0.0;
    double max_drawdown_abs       = 0.0;
    double sharpe_ratio           = 0.0;
    double calmar_ratio           = 0.0;
    double net_profit             = 0.0;
    double gross_profit           = 0.0;
    double gross_loss             = 0.0;
    double avg_win                = 0.0;
    double avg_loss               = 0.0;
    double avg_trade              = 0.0;
    double max_consecutive_wins   = 0.0;
    double max_consecutive_losses = 0.0;
};

#include "engine/backtest_config.hpp"

struct WalkForwardPeriodResult {
    std::string train_start;
    std::string train_end;
    std::string test_start;
    std::string test_end;
    double test_net_profit    = 0.0;
    double test_win_rate      = 0.0;
    double test_profit_factor = 0.0;
    double test_max_drawdown  = 0.0;
};

struct ReportData {
    std::string run_id;
    const BacktestConfig* config = nullptr;
    Stats stats;
    std::vector<EquityPoint> equity_curve;
    std::vector<TradeRecord> trades;
    std::vector<WalkForwardPeriodResult> walk_forward;
};

Stats calculate_stats(const std::vector<Order>& closed_orders,
                      const std::vector<EquityPoint>& equity_curve,
                      double initial_balance);

nlohmann::json to_json(const ReportData& report);
void save_json(const ReportData& report, const std::string& path);
void save_csv_trades(const std::vector<TradeRecord>& trades,
                     const std::string& path);

TradeRecord order_to_trade_record(const Order& o);
