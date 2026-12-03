#pragma once
#include <stdint.h>

#include "trade.hpp"

enum class OrderStatus : uint8_t {
    Rejected,
    Resting,
    PartiallyFilled,
    Filled,
    Modified,
    Cancelled
};

struct OrderResult {
    OrderStatus status;
    Trades trades;
};
