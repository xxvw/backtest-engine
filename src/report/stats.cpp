#include "report/stats.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <stdexcept>

TradeRecord order_to_trade_record(const Order& o) {
    TradeRecord r;
    r.id          = o.id;
    r.symbol      = o.symbol;
    r.side        = (o.side == OrderSide::BUY) ? "BUY" : "SELL";
    r.lot         = o.lot;
    r.open_price  = o.open_price;
    r.close_price = o.close_price;
    r.pnl         = o.pnl;
    r.pips        = o.pips;
    r.open_time   = o.open_time;
    r.close_time  = o.close_time;
    return r;
}

Stats calculate_stats(const std::vector<Order>& closed_orders,
                      const std::vector<EquityPoint>& equity_curve,
                      double initial_balance) {
    Stats s{};
    s.total_trades = static_cast<int>(closed_orders.size());
    if (s.total_trades == 0) return s;

    double gross_profit = 0.0, gross_loss = 0.0;
    double sum_win = 0.0, sum_loss = 0.0;
    int wins = 0, losses = 0;
    int consec_wins = 0, consec_losses = 0;
    int max_consec_wins = 0, max_consec_losses = 0;

    for (const auto& o : closed_orders) {
        if (o.pnl >= 0.0) {
            gross_profit += o.pnl;
            sum_win += o.pnl;
            ++wins;
            ++consec_wins;
            consec_losses = 0;
            max_consec_wins = std::max(max_consec_wins, consec_wins);
        } else {
            gross_loss += o.pnl;
            sum_loss += o.pnl;
            ++losses;
            ++consec_losses;
            consec_wins = 0;
            max_consec_losses = std::max(max_consec_losses, consec_losses);
        }
    }

    s.winning_trades          = wins;
    s.win_rate                = static_cast<double>(wins) / s.total_trades;
    s.gross_profit            = gross_profit;
    s.gross_loss              = gross_loss;
    s.net_profit              = gross_profit + gross_loss;
    s.profit_factor           = (gross_loss != 0.0) ? gross_profit / std::abs(gross_loss) : 0.0;
    s.avg_win                 = (wins > 0)   ? sum_win / wins     : 0.0;
    s.avg_loss                = (losses > 0) ? sum_loss / losses   : 0.0;
    s.avg_trade               = s.net_profit / s.total_trades;
    s.max_consecutive_wins    = static_cast<double>(max_consec_wins);
    s.max_consecutive_losses  = static_cast<double>(max_consec_losses);

    // MDD
    if (!equity_curve.empty()) {
        double peak = equity_curve[0].equity;
        double max_dd_abs = 0.0;
        for (const auto& ep : equity_curve) {
            if (ep.equity > peak) peak = ep.equity;
            double dd = peak - ep.equity;
            if (dd > max_dd_abs) max_dd_abs = dd;
        }
        s.max_drawdown_abs = max_dd_abs;
        s.max_drawdown     = (initial_balance > 0.0) ? max_dd_abs / initial_balance : 0.0;
    }

    // Sharpe ratio (簡易: リターン系列の平均/標準偏差 * sqrt(252))
    if (equity_curve.size() >= 2) {
        std::vector<double> returns;
        for (size_t i = 1; i < equity_curve.size(); ++i) {
            double prev = equity_curve[i - 1].equity;
            if (prev > 0.0) {
                returns.push_back((equity_curve[i].equity - prev) / prev);
            }
        }
        if (!returns.empty()) {
            double mean = std::accumulate(returns.begin(), returns.end(), 0.0) / returns.size();
            double variance = 0.0;
            for (double r : returns) variance += (r - mean) * (r - mean);
            variance /= returns.size();
            double stddev = std::sqrt(variance);
            s.sharpe_ratio = (stddev > 0.0) ? mean / stddev * std::sqrt(252.0) : 0.0;
        }
    }

    // Calmar ratio
    if (s.max_drawdown > 0.0) {
        double annual_return = s.net_profit / initial_balance;
        s.calmar_ratio = annual_return / s.max_drawdown;
    }

    return s;
}

nlohmann::json to_json(const ReportData& report) {
    nlohmann::json j;
    j["run_id"] = report.run_id;

    if (report.config) {
        j["meta"] = {
            {"symbol",          report.config->symbol},
            {"timeframe",       report.config->timeframe},
            {"initial_balance", report.config->initial_balance},
            {"start",           ""},
            {"end",             ""}
        };
    }

    const auto& st = report.stats;
    j["stats"] = {
        {"total_trades",           st.total_trades},
        {"winning_trades",         st.winning_trades},
        {"win_rate",               st.win_rate},
        {"profit_factor",          st.profit_factor},
        {"max_drawdown",           st.max_drawdown},
        {"max_drawdown_abs",       st.max_drawdown_abs},
        {"sharpe_ratio",           st.sharpe_ratio},
        {"calmar_ratio",           st.calmar_ratio},
        {"net_profit",             st.net_profit},
        {"gross_profit",           st.gross_profit},
        {"gross_loss",             st.gross_loss},
        {"avg_win",                st.avg_win},
        {"avg_loss",               st.avg_loss},
        {"avg_trade",              st.avg_trade},
        {"max_consecutive_wins",   st.max_consecutive_wins},
        {"max_consecutive_losses", st.max_consecutive_losses}
    };

    j["equity_curve"] = nlohmann::json::array();
    for (const auto& ep : report.equity_curve) {
        j["equity_curve"].push_back({{"timestamp", ep.timestamp}, {"equity", ep.equity}});
    }

    j["trades"] = nlohmann::json::array();
    for (const auto& tr : report.trades) {
        j["trades"].push_back({
            {"id",          tr.id},
            {"symbol",      tr.symbol},
            {"side",        tr.side},
            {"lot",         tr.lot},
            {"open_price",  tr.open_price},
            {"close_price", tr.close_price},
            {"pnl",         tr.pnl},
            {"pips",        tr.pips},
            {"open_time",   tr.open_time},
            {"close_time",  tr.close_time}
        });
    }

    j["walk_forward"] = nlohmann::json::array();
    for (size_t i = 0; i < report.walk_forward.size(); ++i) {
        const auto& wf = report.walk_forward[i];
        j["walk_forward"].push_back({
            {"period",              static_cast<int>(i + 1)},
            {"train_start",         wf.train_start},
            {"train_end",           wf.train_end},
            {"test_start",          wf.test_start},
            {"test_end",            wf.test_end},
            {"test_net_profit",     wf.test_net_profit},
            {"test_win_rate",       wf.test_win_rate},
            {"test_profit_factor",  wf.test_profit_factor},
            {"test_max_drawdown",   wf.test_max_drawdown}
        });
    }

    return j;
}

void save_json(const ReportData& report, const std::string& path) {
    std::ofstream f(path);
    if (!f.is_open()) throw std::runtime_error("Cannot open output: " + path);
    f << to_json(report).dump(2) << "\n";
}

void save_csv_trades(const std::vector<TradeRecord>& trades,
                     const std::string& path) {
    std::ofstream f(path);
    if (!f.is_open()) throw std::runtime_error("Cannot open output: " + path);
    f << "id,symbol,side,lot,open_price,close_price,pnl,pips,open_time,close_time\n";
    for (const auto& t : trades) {
        f << t.id << "," << t.symbol << "," << t.side << ","
          << t.lot << "," << t.open_price << "," << t.close_price << ","
          << t.pnl << "," << t.pips << ","
          << t.open_time << "," << t.close_time << "\n";
    }
}
