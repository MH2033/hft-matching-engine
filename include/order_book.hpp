#pragma once
#include <map>
#include <memory>
#include <optional>
#include <queue>
#include <unordered_map>
#include <vector>

#include "level.hpp"
#include "order.hpp"
#include "order_result.hpp"
#include "trade.hpp"

struct PriceCompare {
    Side side;

    bool operator()(Price a, Price b) const noexcept { return side == Side::Bid ? a > b : b > a; }
};

using BookSide = std::map<Price, Level, PriceCompare>;

class OrderBook {
private:
    BookSide bids_{PriceCompare{Side::Bid}};
    BookSide asks_{PriceCompare{Side::Ask}};
    std::unordered_map<Id, OrderPointers::iterator> order_index_;

    BookSide& book(Side side) noexcept { return side == Side::Bid ? bids_ : asks_; }

    BookSide& opposite(Side side) noexcept { return side == Side::Bid ? asks_ : bids_; }

    static bool canMatch(const BookSide& book, Price taker_price, Price maker_price) noexcept {
        return !book.key_comp()(taker_price, maker_price);
    }

    bool canFill(Side side, Price price, Quantity quantity) const noexcept;
    Trades matchAgainst(BookSide& opposite, const OrderPointer& order);
    void rest(OrderPointer order);

    // addOrder helpers
    bool isValid(const Order& order) const;
    OrderResult addGTC(OrderPointer order);
    OrderResult addFOK(OrderPointer order);

public:
    OrderBook() { order_index_.reserve(1 << 16); }

    // Order manipulation
    OrderResult addOrder(OrderPointer order);
    OrderResult modifyOrder(Id order_id, Price new_price, Quantity new_quantity);
    OrderResult cancelOrder(Id order_id);

    // L1, L2 info
    std::optional<LevelInfo> getLevelInfo(Side side, std::size_t lvl) const;
};
