#pragma once

#include <cstdint>
#include <string>

enum class OrderSide { BUY, SELL };
enum class OrderStatus { OPEN, CLOSED, CANCELLED };

struct Order {
    int64_t id;
    std::string symbol;
    OrderSide side;
    double lot;
    double open_price;
    double close_price;
    double sl, tp;
    double spread_pips;
    int64_t open_time;
    int64_t close_time;
    OrderStatus status;
    double pnl;
    double pips;
    std::string comment;
};

struct Position {
    Order order;
    double current_price;
    double unrealized_pnl;
};
