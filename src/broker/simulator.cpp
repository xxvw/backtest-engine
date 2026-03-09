#include "broker/simulator.hpp"
#include "engine/simd_broker.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

BrokerSimulator::BrokerSimulator(const BrokerConfig& cfg)
    : cfg_(cfg), balance_(cfg.initial_balance) {}

double BrokerSimulator::calc_pnl(const Order& o, double close_price) const {
    double pip_diff = 0.0;
    if (o.side == OrderSide::BUY) {
        pip_diff = (close_price - o.open_price) / 0.0001;
    } else {
        pip_diff = (o.open_price - close_price) / 0.0001;
    }
    double pnl = pip_diff * cfg_.pip_value * o.lot;
    pnl -= cfg_.commission_per_lot * o.lot;
    return pnl;
}

void BrokerSimulator::finalize_close(Order& o, double close_price) {
    double slippage = cfg_.slippage_pips * 0.0001;
    if (o.side == OrderSide::BUY) {
        close_price -= slippage;
    } else {
        close_price += slippage;
    }
    o.close_price = close_price;
    o.close_time  = current_timestamp;
    o.status      = OrderStatus::CLOSED;
    o.pnl         = calc_pnl(o, close_price);
    if (o.side == OrderSide::BUY) {
        o.pips = (close_price - o.open_price) / 0.0001;
    } else {
        o.pips = (o.open_price - close_price) / 0.0001;
    }
    balance_ += o.pnl;
}

Order BrokerSimulator::open_order(OrderSide side, double lot, double price,
                                  double sl, double tp,
                                  const std::string& comment) {
    Order o{};
    o.id         = next_id_++;
    o.symbol     = current_symbol;
    o.side       = side;
    o.lot        = lot;
    o.sl         = sl;
    o.tp         = tp;
    o.comment    = comment;
    o.status     = OrderStatus::OPEN;
    o.open_time  = current_timestamp;
    o.close_time = 0;
    o.pnl        = 0.0;
    o.pips       = 0.0;
    o.spread_pips = cfg_.spread_pips;

    double slippage = cfg_.slippage_pips * 0.0001;
    double spread   = cfg_.spread_pips   * 0.0001;
    if (side == OrderSide::BUY) {
        o.open_price = price + spread / 2.0 + slippage;
    } else {
        o.open_price = price - spread / 2.0 - slippage;
    }

    open_orders_.push_back(o);
    return o;
}

void BrokerSimulator::close_order(int64_t id, double price) {
    for (auto it = open_orders_.begin(); it != open_orders_.end(); ++it) {
        if (it->id == id) {
            finalize_close(*it, price);
            closed_orders_.push_back(*it);
            open_orders_.erase(it);
            return;
        }
    }
}

void BrokerSimulator::check_sl_tp(const Bar& bar) {
    current_timestamp = bar.timestamp;
    if (open_orders_.empty()) return;

    // SIMD版SL/TP判定
    auto hits = simd_check_sl_tp(open_orders_, bar.high, bar.low);
    if (hits.empty()) return;

    for (const auto& hit : hits) {
        for (auto it = open_orders_.begin(); it != open_orders_.end(); ++it) {
            if (it->id == hit.order_id) {
                finalize_close(*it, hit.trigger_price);
                closed_orders_.push_back(*it);
                open_orders_.erase(it);
                break;
            }
        }
    }
}

void BrokerSimulator::check_sl_tp(const Tick& tick) {
    current_timestamp = tick.timestamp;
    if (open_orders_.empty()) return;

    auto hits = simd_check_sl_tp_tick(open_orders_, tick.bid, tick.ask);
    if (hits.empty()) return;

    for (const auto& hit : hits) {
        for (auto it = open_orders_.begin(); it != open_orders_.end(); ++it) {
            if (it->id == hit.order_id) {
                finalize_close(*it, hit.trigger_price);
                closed_orders_.push_back(*it);
                open_orders_.erase(it);
                break;
            }
        }
    }
}

double BrokerSimulator::get_equity() const {
    double equity = balance_;
    for (const auto& o : open_orders_) {
        equity += calc_pnl(o, o.open_price);
    }
    return equity;
}

void BrokerSimulator::reset() {
    balance_      = cfg_.initial_balance;
    next_id_      = 1;
    open_orders_.clear();
    closed_orders_.clear();
    current_timestamp = 0;
}
