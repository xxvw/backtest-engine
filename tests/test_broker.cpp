#include <gtest/gtest.h>
#include "broker/simulator.hpp"

class BrokerTest : public ::testing::Test {
protected:
    BrokerConfig cfg;
    void SetUp() override {
        cfg.spread_pips        = 0.0;
        cfg.slippage_pips      = 0.0;
        cfg.commission_per_lot = 0.0;
        cfg.initial_balance    = 10000.0;
        cfg.pip_value          = 10.0;
        cfg.leverage           = 100.0;
    }
};

TEST_F(BrokerTest, InitialBalance) {
    BrokerSimulator broker(cfg);
    EXPECT_DOUBLE_EQ(broker.get_balance(), 10000.0);
}

TEST_F(BrokerTest, BuyOrderPnlPositive) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    auto order = broker.open_order(OrderSide::BUY, 1.0, 1.1000, 0.0, 0.0);
    EXPECT_EQ(order.side, OrderSide::BUY);

    broker.current_timestamp = 2000;
    broker.close_order(order.id, 1.1050);

    const auto& closed = broker.get_closed_orders();
    ASSERT_EQ(closed.size(), 1u);
    // 50 pips * 10 USD/pip * 1 lot = 500
    EXPECT_NEAR(closed[0].pnl, 500.0, 1.0);
}

TEST_F(BrokerTest, SellOrderPnlPositive) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    auto order = broker.open_order(OrderSide::SELL, 1.0, 1.1050, 0.0, 0.0);

    broker.current_timestamp = 2000;
    broker.close_order(order.id, 1.1000);

    const auto& closed = broker.get_closed_orders();
    ASSERT_EQ(closed.size(), 1u);
    EXPECT_NEAR(closed[0].pnl, 500.0, 1.0);
}

TEST_F(BrokerTest, SLTriggeredBuy) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    // BUY @ 1.1000, SL @ 1.0980 (-20 pips)
    broker.open_order(OrderSide::BUY, 1.0, 1.1000, 1.0980, 1.1040);

    Bar bar{};
    bar.timestamp = 2000;
    bar.open      = 1.0990;
    bar.high      = 1.0995;
    bar.low       = 1.0975;  // SL=1.0980 を下抜け
    bar.close     = 1.0980;

    broker.check_sl_tp(bar);

    EXPECT_EQ(broker.get_open_orders().size(), 0u);
    EXPECT_EQ(broker.get_closed_orders().size(), 1u);
    // -20 pip * 10 USD * 1 lot = -200
    EXPECT_NEAR(broker.get_closed_orders()[0].pnl, -200.0, 1.0);
}

TEST_F(BrokerTest, TPTriggeredBuy) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    broker.open_order(OrderSide::BUY, 1.0, 1.1000, 1.0980, 1.1040);

    Bar bar{};
    bar.timestamp = 2000;
    bar.open      = 1.1020;
    bar.high      = 1.1045;  // TP=1.1040 を上抜け
    bar.low       = 1.1010;
    bar.close     = 1.1040;

    broker.check_sl_tp(bar);

    EXPECT_EQ(broker.get_open_orders().size(), 0u);
    EXPECT_EQ(broker.get_closed_orders().size(), 1u);
    EXPECT_NEAR(broker.get_closed_orders()[0].pnl, 400.0, 1.0);
}

TEST_F(BrokerTest, SLTriggeredSell) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    broker.open_order(OrderSide::SELL, 1.0, 1.1000, 1.1020, 1.0960);

    Bar bar{};
    bar.timestamp = 2000;
    bar.open      = 1.1010;
    bar.high      = 1.1025;  // SL=1.1020 を上抜け
    bar.low       = 1.1005;
    bar.close     = 1.1020;

    broker.check_sl_tp(bar);

    EXPECT_EQ(broker.get_open_orders().size(), 0u);
    EXPECT_EQ(broker.get_closed_orders().size(), 1u);
    EXPECT_NEAR(broker.get_closed_orders()[0].pnl, -200.0, 1.0);
}

TEST_F(BrokerTest, BalanceUpdatesAfterClose) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    auto order = broker.open_order(OrderSide::BUY, 1.0, 1.1000, 0.0, 0.0);
    broker.current_timestamp = 2000;
    broker.close_order(order.id, 1.1050);

    EXPECT_NEAR(broker.get_balance(), 10500.0, 1.0);
}

TEST_F(BrokerTest, Reset) {
    BrokerSimulator broker(cfg);
    broker.current_timestamp = 1000;
    broker.open_order(OrderSide::BUY, 1.0, 1.1000, 0.0, 0.0);
    broker.reset();

    EXPECT_DOUBLE_EQ(broker.get_balance(), 10000.0);
    EXPECT_EQ(broker.get_open_orders().size(), 0u);
    EXPECT_EQ(broker.get_closed_orders().size(), 0u);
}
