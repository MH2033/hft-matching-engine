#pragma once
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

#include "order.hpp"

struct LevelInfo {
    Price price_;
    Quantity tot_ = 0;
    std::size_t order_count = 0;

    LevelInfo(Price price) : price_(price) {}
};

class Level : private LevelInfo {
private:
    OrderPointers orders_;

public:
    explicit Level(Price price) noexcept : LevelInfo(price) {}

    const LevelInfo& getInfo() const noexcept { return *this; }

    Price getPrice() const noexcept { return price_; }

    Quantity getTotalQuantity() const noexcept { return tot_; }

    std::size_t getOrderCount() const noexcept { return order_count; }

    bool empty() const noexcept { return orders_.empty(); }

    const OrderPointer& front() const noexcept { return orders_.front(); }

    OrderPointers::iterator add(OrderPointer order) {
        tot_ += order->getRemainingQuantity();
        orders_.push_back(std::move(order));
        ++order_count;
        return std::prev(orders_.end());
    }

    void remove(OrderPointers::iterator it) noexcept {
        tot_ -= (*it)->getRemainingQuantity();
        orders_.erase(it);
        --order_count;
    }

    Quantity fillFront(Quantity quant) noexcept {
        auto& order = orders_.front();
        Quantity filled = std::min(quant, order->getRemainingQuantity());
        order->fill(filled);
        tot_ -= filled;
        return filled;
    }

    void popFront() noexcept {
        tot_ -= orders_.front()->getRemainingQuantity();
        orders_.pop_front();
        --order_count;
    }
};
