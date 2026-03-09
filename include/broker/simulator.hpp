#pragma once

#include "core/bar.hpp"
#include "core/order.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct BrokerConfig {
    double spread_pips       = 1.5;
    double slippage_pips     = 0.5;
    double commission_per_lot = 7.0;
    double initial_balance   = 10000.0;
    double pip_value         = 10.0;
    double leverage          = 100.0;
};

class BrokerSimulator {
public:
    explicit BrokerSimulator(const BrokerConfig& cfg);

    Order open_order(OrderSide side, double lot, double price,
                     double sl, double tp, const std::string& comment = "");

    void close_order(int64_t id, double price);

    void check_sl_tp(const Bar& bar);
    void check_sl_tp(const Tick& tick);

    const std::vector<Order>& get_open_orders()   const { return open_orders_; }
    const std::vector<Order>& get_closed_orders() const { return closed_orders_; }

    double get_balance()   const { return balance_; }
    double get_equity()    const;

    void reset();

    int64_t current_timestamp = 0;
    std::string current_symbol;

private:
    BrokerConfig cfg_;
    double balance_;
    int64_t next_id_ = 1;
    std::vector<Order> open_orders_;
    std::vector<Order> closed_orders_;

    double calc_pnl(const Order& o, double close_price) const;
    void finalize_close(Order& o, double close_price);
};
