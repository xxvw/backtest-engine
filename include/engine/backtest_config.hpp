#pragma once

#include "broker/simulator.hpp"
#include <string>

struct BacktestConfig {
    std::string symbol;
    std::string timeframe;
    std::string data_path;
    double initial_balance = 10000.0;
    BrokerConfig broker_config;
    std::string output_path;
};
