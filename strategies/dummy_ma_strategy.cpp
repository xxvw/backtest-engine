#include "dummy_ma_strategy.hpp"

DummyMAStrategy::DummyMAStrategy(int fast_period, int slow_period, double lot)
    : lot_(lot)
    , sma_(static_cast<std::size_t>(fast_period),
           static_cast<std::size_t>(slow_period))
{}

void DummyMAStrategy::on_bar(const Bar& bar, BrokerSimulator& broker) {
    // push_with_prev: 前バーのSMAを保存してから新値を追加（O(1)）
    sma_.push_with_prev(bar.close);

    if (!sma_.ready()) return;

    const double fast_ma   = sma_.fast_sma();
    const double slow_ma   = sma_.slow_sma();
    const double prev_fast = sma_.prev_fast_sma();
    const double prev_slow = sma_.prev_slow_sma();

    const bool golden_cross = (prev_fast <= prev_slow) && (fast_ma > slow_ma);
    const bool dead_cross   = (prev_fast >= prev_slow) && (fast_ma < slow_ma);

    if (!golden_cross && !dead_cross) return;

    const auto& open_orders = broker.get_open_orders();
    const double price    = bar.close;
    const double sl_dist  = sl_pips_ * 0.0001;
    const double tp_dist  = tp_pips_ * 0.0001;

    if (golden_cross) {
        // 既存SELLをクローズ
        std::vector<int64_t> to_close;
        to_close.reserve(open_orders.size());
        for (const auto& o : open_orders) {
            if (o.side == OrderSide::SELL) to_close.push_back(o.id);
        }
        for (int64_t id : to_close) broker.close_order(id, price);

        if (broker.get_open_orders().empty()) {
            broker.open_order(OrderSide::BUY, lot_, price,
                              price - sl_dist, price + tp_dist, "golden_cross");
        }
    } else {
        // 既存BUYをクローズ
        std::vector<int64_t> to_close;
        to_close.reserve(open_orders.size());
        for (const auto& o : open_orders) {
            if (o.side == OrderSide::BUY) to_close.push_back(o.id);
        }
        for (int64_t id : to_close) broker.close_order(id, price);

        if (broker.get_open_orders().empty()) {
            broker.open_order(OrderSide::SELL, lot_, price,
                              price + sl_dist, price - tp_dist, "dead_cross");
        }
    }
}
