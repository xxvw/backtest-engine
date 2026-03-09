#include <gtest/gtest.h>
#include "report/stats.hpp"
#include "core/order.hpp"

static Order make_order(int64_t id, double pnl, OrderSide side = OrderSide::BUY) {
    Order o{};
    o.id          = id;
    o.side        = side;
    o.lot         = 0.1;
    o.open_price  = 1.1000;
    o.close_price = (pnl >= 0) ? 1.1050 : 1.0960;
    o.pnl         = pnl;
    o.pips        = pnl / 10.0;
    o.open_time   = 1000;
    o.close_time  = 2000;
    o.status      = OrderStatus::CLOSED;
    return o;
}

TEST(StatsTest, EmptyOrders) {
    std::vector<Order> orders;
    std::vector<EquityPoint> eq;
    auto st = calculate_stats(orders, eq, 10000.0);
    EXPECT_EQ(st.total_trades, 0);
    EXPECT_DOUBLE_EQ(st.win_rate, 0.0);
}

TEST(StatsTest, WinRate) {
    std::vector<Order> orders = {
        make_order(1,  100.0),
        make_order(2,  50.0),
        make_order(3, -80.0),
        make_order(4,  60.0),
    };
    std::vector<EquityPoint> eq = {{1000, 10000}, {2000, 10100}};
    auto st = calculate_stats(orders, eq, 10000.0);

    EXPECT_EQ(st.total_trades, 4);
    EXPECT_EQ(st.winning_trades, 3);
    EXPECT_NEAR(st.win_rate, 0.75, 1e-9);
}

TEST(StatsTest, ProfitFactor) {
    std::vector<Order> orders = {
        make_order(1,  100.0),
        make_order(2, -50.0),
    };
    std::vector<EquityPoint> eq = {{1000, 10000}, {2000, 10050}};
    auto st = calculate_stats(orders, eq, 10000.0);

    EXPECT_NEAR(st.gross_profit, 100.0, 1e-9);
    EXPECT_NEAR(st.gross_loss,   -50.0, 1e-9);
    EXPECT_NEAR(st.profit_factor, 2.0, 1e-9);
    EXPECT_NEAR(st.net_profit, 50.0, 1e-9);
}

TEST(StatsTest, MaxDrawdown) {
    // 10000 → 10500 → 9800 → 10200
    std::vector<EquityPoint> eq = {
        {1000, 10000.0},
        {2000, 10500.0},
        {3000,  9800.0},
        {4000, 10200.0},
    };
    std::vector<Order> orders = {make_order(1, 200.0)};
    auto st = calculate_stats(orders, eq, 10000.0);

    // peak=10500, min=9800 → MDD_abs=700
    EXPECT_NEAR(st.max_drawdown_abs, 700.0, 1e-6);
    EXPECT_NEAR(st.max_drawdown, 700.0 / 10000.0, 1e-6);
}

TEST(StatsTest, ConsecutiveWinsLosses) {
    std::vector<Order> orders = {
        make_order(1,  10.0),
        make_order(2,  10.0),
        make_order(3,  10.0),
        make_order(4, -5.0),
        make_order(5, -5.0),
    };
    std::vector<EquityPoint> eq = {{1000, 10000}, {2000, 10030}};
    auto st = calculate_stats(orders, eq, 10000.0);

    EXPECT_DOUBLE_EQ(st.max_consecutive_wins,   3.0);
    EXPECT_DOUBLE_EQ(st.max_consecutive_losses, 2.0);
}

TEST(StatsTest, ToJson) {
    ReportData report;
    report.run_id = "test123";
    report.config = nullptr;

    auto j = to_json(report);
    EXPECT_EQ(j["run_id"].get<std::string>(), "test123");
    EXPECT_TRUE(j.contains("stats"));
    EXPECT_TRUE(j.contains("equity_curve"));
    EXPECT_TRUE(j.contains("trades"));
    EXPECT_TRUE(j.contains("walk_forward"));
}
