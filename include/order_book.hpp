#pragma once

#include <vector>

#include "order.hpp"

template <template <typename...> class Container>
using Orders = Container<Order>;

struct Level {
private:
    Price price;
    Orders<std::vector> order_list;
};

template <template <typename...> class Container>
using Levels = Container<Level>;

class OrderBook {
private:
    Levels<std::vector> bids, asks;
};
