#pragma once

#include "strategy/strategy_base.hpp"
#include "engine/ring_buffer.hpp"
#include <string>

// DualSmaEngine の MaxPeriod: コンパイル時定数
// 最大 slow_period が 200 以下を想定
static constexpr std::size_t MA_MAX_PERIOD = 200;

class DummyMAStrategy : public StrategyBase {
public:
    DummyMAStrategy(int fast_period, int slow_period, double lot);

    void on_bar(const Bar& bar, BrokerSimulator& broker) override;
    std::string name() const override { return "DummyMA"; }

private:
    double lot_;
    double sl_pips_ = 20.0;
    double tp_pips_ = 40.0;

    // deque → DualSmaEngine に置き換え（O(1) MA計算）
    DualSmaEngine<MA_MAX_PERIOD> sma_;
};
