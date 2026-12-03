#include "order_book.hpp"

template <typename BookSide>
Trades OrderBook::matchAgainst(BookSide& opposite, const OrderPointer& order) {
    Trades trades;
    trades.reserve(10);
    auto taker_side = order->getSide();
    auto taker_price = order->getPrice();

    auto level_it = opposite.begin();
    while (level_it != opposite.end() && order->getRemainingQuantity() > 0) {
        auto& [level_price, level] = *level_it;
        if (!canMatch(taker_side, taker_price, level_price))
            break;

        while (!level.empty() && order->getRemainingQuantity() > 0) {
            const auto& maker = level.front();
            Quantity filled = level.fillFront(order->getRemainingQuantity());
            order->fill(filled);
            trades.push_back({order->getId(), maker->getId(), level_price, filled, taker_side});
            if (maker->getRemainingQuantity() == 0) {
                order_index_.erase(maker->getId());
                level.popFront();
            }
        }

        if (level.empty())
            level_it = opposite.erase(level_it);
    }

    return trades;
}

Trades OrderBook::matchLimit(OrderPointer order) {
    Trades trades =
        order->getSide() == Side::Ask ? matchAgainst(bids_, order) : matchAgainst(asks_, order);

    if (order->getRemainingQuantity() > 0)
        rest(order);

    return trades;
}

OrderResult OrderBook::addOrder(OrderPointer order) {
    if (order->getType() != OrderType::Limit || order->getTif() != TimeInForce::GTC)
        return {OrderStatus::Rejected, {}};
    if (order->getRemainingQuantity() == 0 || order_index_.contains(order->getId()))
        return {OrderStatus::Rejected, {}};

    Trades trades = matchLimit(order);

    if (order->getRemainingQuantity() == 0)
        return {OrderStatus::Filled, std::move(trades)};
    if (trades.empty())
        return {OrderStatus::Resting, std::move(trades)};
    return {OrderStatus::PartiallyFilled, std::move(trades)};
}

void OrderBook::rest(OrderPointer order) {
    auto id = order->getId();
    auto price = order->getPrice();
    auto& level = order->getSide() == Side::Bid ? bids_.try_emplace(price, price).first->second
                                                : asks_.try_emplace(price, price).first->second;
    order_index_.emplace(id, level.add(std::move(order)));
}

OrderResult OrderBook::cancelOrder(Id order_id) {
    auto index_it = order_index_.find(order_id);
    if (index_it == order_index_.end())
        return {OrderStatus::Rejected, {}};

    auto order_it = index_it->second;
    auto price = (*order_it)->getPrice();
    if ((*order_it)->getSide() == Side::Ask) {
        auto level_it = asks_.find(price);
        level_it->second.remove(order_it);
        if (level_it->second.empty())
            asks_.erase(level_it);
    } else {
        auto level_it = bids_.find(price);
        level_it->second.remove(order_it);
        if (level_it->second.empty())
            bids_.erase(level_it);
    }

    order_index_.erase(index_it);
    return {OrderStatus::Cancelled, {}};
}
