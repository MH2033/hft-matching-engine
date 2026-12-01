#pragma once

#include <map>
#include <queue>
#include <vector>

#include "order.hpp"

template <template <typename...> class Container>
using Orders = Container<Order>;

struct Level {
private:
    Price price;
    Orders<std::deque> order_list;
};

class OrderBook {
private:
    std::map<Price, Level, std::greater<Price>> bids, asks;
};
