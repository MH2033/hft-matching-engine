#pragma once
#include <map>
#include <memory>
#include <queue>
#include <unordered_map>
#include <vector>

#include "level.hpp"
#include "order.hpp"
#include "trade.hpp"

class OrderBook {
private:
    std::map<Price, Level, std::greater<Price>> bids_;
    std::map<Price, Level, std::less<Price>> asks_;
    std::unordered_map<Id, OrderPointers::iterator> order_index_;

public:
    Trades addOrder(OrderPointer order);
    Trades modifyOrder(Id order_id);
    void cancelOrder(Id order_id);
};
