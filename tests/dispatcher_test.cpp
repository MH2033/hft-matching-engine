#include <gtest/gtest.h>

#include <vector>

#include "dispatcher.hpp"

namespace {

Message add(Id id, Side side, Quantity quantity, Price price, TimeInForce tif = TimeInForce::GTC) {
    return {0, id, 1, quantity, price, MessageType::Add, side, OrderType::Limit, tif};
}

Message cancel(Id id) {
    return {0, id, 0, 0, 0, MessageType::Cancel, Side::Bid, OrderType::Limit, TimeInForce::GTC};
}

Message modify(Id id, Price price, Quantity quantity) {
    return {0, id, 0, quantity, price, MessageType::Modify, Side::Bid, OrderType::Limit, TimeInForce::GTC};
}

std::vector<ExecReport> run(const std::vector<Message>& msgs) {
    Dispatcher d;
    std::vector<ExecReport> out;
    std::size_t acks = 0;
    auto drain = [&] {
        while (auto r = d.poll()) {
            out.push_back(*r);
            if (r->type == ReportType::Ack)
                ++acks;
        }
    };

    for (const auto& msg : msgs)
        while (!d.submit(msg))
            drain();
    while (acks < msgs.size())
        drain();
    return out;
}

void expectFill(const ExecReport& r, uint64_t seq, Id taker, Id maker, Price price, Quantity quantity) {
    EXPECT_EQ(r.seq, seq);
    EXPECT_EQ(r.type, ReportType::Fill);
    EXPECT_EQ(r.trade.taker_order_id, taker);
    EXPECT_EQ(r.trade.maker_order_id, maker);
    EXPECT_EQ(r.trade.price, price);
    EXPECT_EQ(r.trade.quantity, quantity);
}

void expectAck(const ExecReport& r, uint64_t seq, OrderStatus status) {
    EXPECT_EQ(r.seq, seq);
    EXPECT_EQ(r.type, ReportType::Ack);
    EXPECT_EQ(r.status, status);
}

}  // namespace

TEST(Dispatcher, RestingOrderIsAcked) {
    auto r = run({add(1, Side::Bid, 10, 100)});
    ASSERT_EQ(r.size(), 1u);
    expectAck(r[0], 0, OrderStatus::Resting);
}

TEST(Dispatcher, CrossingOrderFillsAtMakerPrice) {
    auto r = run({add(1, Side::Ask, 5, 100), add(2, Side::Bid, 3, 101)});
    ASSERT_EQ(r.size(), 3u);
    expectAck(r[0], 0, OrderStatus::Resting);
    expectFill(r[1], 1, 2, 1, 100, 3);
    EXPECT_EQ(r[1].trade.taker_side, Side::Bid);
    expectAck(r[2], 1, OrderStatus::Filled);
}

TEST(Dispatcher, PriceTimePriority) {
    auto r = run({add(1, Side::Ask, 2, 100),
                  add(2, Side::Ask, 2, 100),
                  add(3, Side::Ask, 2, 99),
                  add(4, Side::Bid, 5, 100)});
    ASSERT_EQ(r.size(), 7u);
    expectFill(r[3], 3, 4, 3, 99, 2);
    expectFill(r[4], 3, 4, 1, 100, 2);
    expectFill(r[5], 3, 4, 2, 100, 1);
    expectAck(r[6], 3, OrderStatus::Filled);
}

TEST(Dispatcher, PartialFillRestsRemainder) {
    auto r = run({add(1, Side::Ask, 2, 100), add(2, Side::Bid, 5, 100), add(3, Side::Ask, 3, 100)});
    ASSERT_EQ(r.size(), 5u);
    expectFill(r[1], 1, 2, 1, 100, 2);
    expectAck(r[2], 1, OrderStatus::PartiallyFilled);
    expectFill(r[3], 2, 3, 2, 100, 3);
    expectAck(r[4], 2, OrderStatus::Filled);
}

TEST(Dispatcher, FillOrKill) {
    auto r = run({add(1, Side::Ask, 5, 100),
                  add(2, Side::Ask, 5, 101),
                  add(3, Side::Bid, 11, 101, TimeInForce::FOK),
                  add(4, Side::Bid, 10, 101, TimeInForce::FOK)});
    ASSERT_EQ(r.size(), 6u);
    expectAck(r[2], 2, OrderStatus::Cancelled);
    expectFill(r[3], 3, 4, 1, 100, 5);
    expectFill(r[4], 3, 4, 2, 101, 5);
    expectAck(r[5], 3, OrderStatus::Filled);
}

TEST(Dispatcher, CancelAndModify) {
    auto r = run({add(1, Side::Bid, 5, 100), modify(1, 101, 8), cancel(1), cancel(1)});
    ASSERT_EQ(r.size(), 4u);
    expectAck(r[1], 1, OrderStatus::Modified);
    expectAck(r[2], 2, OrderStatus::Cancelled);
    expectAck(r[3], 3, OrderStatus::Rejected);
}

TEST(Dispatcher, RejectsInvalidOrders) {
    auto r = run({add(1, Side::Bid, 5, 100, TimeInForce::IOC),
                  add(2, Side::Bid, 0, 100),
                  add(3, Side::Bid, 5, 100),
                  add(3, Side::Bid, 5, 100)});
    ASSERT_EQ(r.size(), 4u);
    expectAck(r[0], 0, OrderStatus::Rejected);
    expectAck(r[1], 1, OrderStatus::Rejected);
    expectAck(r[2], 2, OrderStatus::Resting);
    expectAck(r[3], 3, OrderStatus::Rejected);
}
