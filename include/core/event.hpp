#pragma once

#include "bar.hpp"
#include "order.hpp"
#include <cstdint>

enum class EventType { BAR, TICK, ORDER_OPEN, ORDER_CLOSE, END_OF_DATA };

struct Event {
    EventType type;
    int64_t timestamp;
    Bar bar;
    Tick tick;
    Order order;
};
