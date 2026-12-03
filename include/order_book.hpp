#pragma once
#include <map>
#include <memory>
#include <queue>
#include <unordered_map>
#include <vector>

#include "add_result.hpp"
#include "level.hpp"
#include "order.hpp"
#include "trade.hpp"

class OrderBook {
private:
    std::map<Price, Level, std::greater<Price>> bids_;
    std::map<Price, Level, std::less<Price>> asks_;
    std::unordered_map<Id, OrderPointers::iterator> order_index_;

    static constexpr bool canMatch(Side taker_side, Price taker_price, Price maker_price) noexcept {
        if (taker_side == Side::Ask)
            return taker_price <= maker_price;
        return taker_price >= maker_price;
    }

    template <typename BookSide>
    Trades matchAgainst(BookSide& opposite, const OrderPointer& order);
    Trades matchLimit(OrderPointer order);
    void rest(OrderPointer order);

public:
    AddResult addOrder(OrderPointer order);
    Trades modifyOrder(Id order_id);
    void cancelOrder(Id order_id);
};
