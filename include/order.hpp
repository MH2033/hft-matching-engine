
#pragma once

#include <stdint.h>

using Id = uint32_t;
using Quantity = uint32_t;
using Quantity = uint32_t;
using Price = int32_t;

enum class OrderType : uint8_t {
    Limit,
    Market,
    StopLoss,
    StopLimit,
    Pegged,
    TrailingStop
};

enum class TimeInForce : uint8_t {
    GTC,
    Day,
    GTD,
    GTT,
    IOC,
    FOK,
    AtClose,
    AtOpen
};

enum class Side : uint8_t {
    Bid,
    Ask
};

class Order {
private:
    Id _id;
    Quantity _orig_quantity;
    Quantity _remaining_quantity;
    Price _price;
    OrderType _type;
    TimeInForce _tif;
};