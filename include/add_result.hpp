#pragma once
#include <stdint.h>

#include "trade.hpp"

enum class AddStatus : uint8_t {
    Rejected,
    Resting,
    PartiallyFilled,
    Filled
};

struct AddResult {
    AddStatus status;
    Trades trades;
};
