#pragma once
#include <map>
#include <memory>
#include <optional>
#include <queue>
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
    std::vector<std::optional<Orders::iterator>> order_index_;

    BookSide& book(Side side) noexcept { return side == Side::Bid ? bids_ : asks_; }

    BookSide& opposite(Side side) noexcept { return side == Side::Bid ? asks_ : bids_; }

    bool isResting(Id id) const noexcept { return id < order_index_.size() && order_index_[id]; }

    static bool canMatch(const BookSide& book, Price taker_price, Price maker_price) noexcept {
        return !book.key_comp()(taker_price, maker_price);
    }

    bool canFill(Side side, Price price, Quantity quantity) const noexcept;
    Trades matchAgainst(BookSide& opposite, Order& order);
    void rest(const Order& order);

    // addOrder helpers
    bool isValid(const Order& order) const;
    OrderResult addGTC(Order& order);
    OrderResult addFOK(Order& order);

public:
    OrderBook() { order_index_.resize(1 << 20); }

    // Order manipulation
    OrderResult addOrder(Order order);
    OrderResult modifyOrder(Id order_id, Price new_price, Quantity new_quantity);
    OrderResult cancelOrder(Id order_id);

    // L1, L2 info
    std::optional<LevelInfo> getLevelInfo(Side side, std::size_t lvl) const;
};
