#pragma once

#include <vector>

#include "order.hpp"

struct Trade {
    Id taker_order_id;
    Id maker_order_id;
    Price price;
    Quantity quantity;
    Side taker_side;
};

using Trades = std::vector<Trade>;