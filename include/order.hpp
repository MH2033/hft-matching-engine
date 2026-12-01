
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
    Id _owner;
    Quantity _init_quantity;
    Quantity _sold_quantity;
    Price _price;
    OrderType _type;
    TimeInForce _tif;

public:
    Order(Id id, Id owner, Quantity init_quantity, Price price, OrderType type, TimeInForce tif)
        : _id(id),
          _owner(owner),
          _init_quantity(init_quantity),
          _sold_quantity(0),
          _price(price),
          _type(type),
          _tif(tif) {}
};