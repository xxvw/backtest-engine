#pragma once

#include "core/bar.hpp"
#include "broker/simulator.hpp"
#include <string>

class StrategyBase {
public:
    virtual ~StrategyBase() = default;
    virtual void on_bar(const Bar& bar, BrokerSimulator& broker) = 0;
    virtual void on_tick(const Tick& tick, BrokerSimulator& broker) {}
    virtual std::string name() const = 0;
};
