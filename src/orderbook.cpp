#include "order_book.hpp"

bool OrderBook::canFill(Side side, Price price, Quantity quantity) const noexcept {
    const auto& opposite = (side == Side::Bid) ? asks_ : bids_;

    for (const auto& [level_price, level] : opposite) {
        if (!canMatch(opposite, price, level_price))
            break;
        if (level.getTotalQuantity() >= quantity)
            return true;
        quantity -= level.getTotalQuantity();
    }

    return false;
}

Trades OrderBook::matchAgainst(BookSide& opposite, const OrderPointer& order) {
    Trades trades;
    trades.reserve(10);
    auto taker_side = order->getSide();
    auto taker_price = order->getPrice();

    auto level_it = opposite.begin();
    while (level_it != opposite.end() && order->getRemainingQuantity() > 0) {
        auto& [level_price, level] = *level_it;
        if (!canMatch(opposite, taker_price, level_price))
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

bool OrderBook::isValid(const Order& order) const {
    return order.getType() == OrderType::Limit && order.getRemainingQuantity() > 0 &&
           !order_index_.contains(order.getId());
}

OrderResult OrderBook::addGTC(OrderPointer order) {
    Trades trades = matchAgainst(opposite(order->getSide()), order);

    if (order->getRemainingQuantity() == 0)
        return {OrderStatus::Filled, std::move(trades)};

    rest(order);
    if (trades.empty())
        return {OrderStatus::Resting, std::move(trades)};
    return {OrderStatus::PartiallyFilled, std::move(trades)};
}

OrderResult OrderBook::addFOK(OrderPointer order) {
    if (!canFill(order->getSide(), order->getPrice(), order->getRemainingQuantity()))
        return {OrderStatus::Cancelled, {}};

    return {OrderStatus::Filled, matchAgainst(opposite(order->getSide()), order)};
}

OrderResult OrderBook::addOrder(OrderPointer order) {
    if (!isValid(*order))
        return {OrderStatus::Rejected, {}};

    switch (order->getTif()) {
    case TimeInForce::GTC:
        return addGTC(std::move(order));
    case TimeInForce::FOK:
        return addFOK(std::move(order));
    default:
        return {OrderStatus::Rejected, {}};
    }
}

void OrderBook::rest(OrderPointer order) {
    auto id = order->getId();
    auto price = order->getPrice();
    auto& level = book(order->getSide()).try_emplace(price, price).first->second;
    order_index_.emplace(id, level.add(std::move(order)));
}

OrderResult OrderBook::cancelOrder(Id order_id) {
    auto index_it = order_index_.find(order_id);
    if (index_it == order_index_.end())
        return {OrderStatus::Rejected, {}};

    auto order_it = index_it->second;
    auto& side = book((*order_it)->getSide());
    auto level_it = side.find((*order_it)->getPrice());
    level_it->second.remove(order_it);
    if (level_it->second.empty())
        side.erase(level_it);

    order_index_.erase(index_it);
    return {OrderStatus::Cancelled, {}};
}

OrderResult OrderBook::modifyOrder(Id order_id, Price new_price, Quantity new_quantity) {
    auto index_it = order_index_.find(order_id);
    if (index_it == order_index_.end() || new_quantity == 0)
        return {OrderStatus::Rejected, {}};

    const auto& order = *index_it->second;
    Quantity filled = order->getInitQuantity() - order->getRemainingQuantity();
    if (new_quantity <= filled)
        return cancelOrder(order_id);

    auto new_order = std::make_shared<Order>(order_id,
                                             order->getOwner(),
                                             order->getSide(),
                                             new_quantity,
                                             new_price,
                                             order->getType(),
                                             order->getTif());
    new_order->fill(filled);
    cancelOrder(order_id);

    auto result = addOrder(std::move(new_order));
    if (result.status == OrderStatus::Resting)
        result.status = OrderStatus::Modified;
    return result;
}

std::optional<LevelInfo> OrderBook::getLevelInfo(Side side, std::size_t lvl) const {
    const auto& levels = (side == Side::Bid) ? bids_ : asks_;
    if (lvl >= levels.size())
        return std::nullopt;

    return std::next(levels.begin(), static_cast<std::ptrdiff_t>(lvl))->second.getInfo();
}