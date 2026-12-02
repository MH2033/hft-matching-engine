
#pragma once
#include <list>
#include <memory>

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
    Id id_;
    Id owner_;
    Side side_;
    Quantity init_quantity_;
    Quantity rem_quantity_;
    Price price_;
    OrderType type_;
    TimeInForce tif_;

public:
    Order(Id id,
          Id owner,
          Side side,
          Quantity init_quantity,
          Price price,
          OrderType type,
          TimeInForce tif)
        : id_(id),
          owner_(owner),
          side_(side),
          init_quantity_(init_quantity),
          rem_quantity_(init_quantity),
          price_(price),
          type_(type),
          tif_(tif) {}

    Id getId() const noexcept { return id_; }

    Id getOwner() const noexcept { return owner_; }

    Side getSide() const noexcept { return side_; }

    Quantity getInitQuantity() const noexcept { return init_quantity_; }

    Quantity getRemainingQuantity() const noexcept { return rem_quantity_; }

    Price getPrice() const noexcept { return price_; }

    OrderType getType() const noexcept { return type_; }

    TimeInForce getTif() const noexcept { return tif_; }

    Quantity fill(Quantity quant) {
        if (quant > rem_quantity_)
            throw "Fill qunatity exceeds remaining quantity";
        return rem_quantity_ -= quant;
    }
};

using OrderPointer = std::unique_ptr<Order>;
using OrderPointers = std::list<OrderPointer>;