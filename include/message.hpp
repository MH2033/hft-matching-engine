#pragma once
#include <stdint.h>

#include "order.hpp"
#include "order_result.hpp"
#include "trade.hpp"

enum class MessageType : uint8_t {
    Add,
    Cancel,
    Modify
};

struct Message {
    uint64_t seq;
    Id order_id;
    Id owner;
    Quantity quantity;
    Price price;
    MessageType type;
    Side side;
    OrderType order_type;
    TimeInForce tif;
};

enum class ReportType : uint8_t {
    Fill,
    Ack
};

struct ExecReport {
    uint64_t seq;
    Trade trade;
    ReportType type;
    OrderStatus status;
};
