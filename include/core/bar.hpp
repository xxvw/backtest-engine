#pragma once

#include <cstdint>
#include <string>

struct Bar {
    int64_t timestamp;
    double open, high, low, close, volume;
    std::string symbol;
    std::string timeframe;
};

struct Tick {
    int64_t timestamp;
    double bid, ask, volume;
    std::string symbol;
};

int timeframe_to_seconds(const std::string& tf);
