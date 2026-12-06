#pragma once
#include <random>
#include <vector>

#include "message.hpp"

class Workload {
private:
    struct Live {
        Id id;
        Side side;
    };

    std::mt19937_64 rng_;
    std::vector<Live> live_;
    Id next_id_ = 1;
    Price mid_ = 10000;

    uint32_t uniform(uint32_t lo, uint32_t hi) {
        return std::uniform_int_distribution<uint32_t>(lo, hi)(rng_);
    }

    Price passivePrice(Side side) {
        auto offset = static_cast<Price>(uniform(1, 20));
        return side == Side::Bid ? mid_ - offset : mid_ + offset;
    }

    Message add() {
        Side side = uniform(0, 1) ? Side::Bid : Side::Ask;
        Price price = passivePrice(side);
        if (uniform(0, 99) < 10) {
            auto through = static_cast<Price>(uniform(0, 5));
            price = side == Side::Bid ? mid_ + through : mid_ - through;
        }

        TimeInForce tif = uniform(0, 99) < 5 ? TimeInForce::FOK : TimeInForce::GTC;
        Id id = next_id_++;
        if (tif == TimeInForce::GTC)
            live_.push_back({id, side});

        return {0, id, uniform(1, 50), uniform(1, 100), price, MessageType::Add, side, OrderType::Limit, tif};
    }

    Message cancel() {
        if (live_.empty())
            return add();

        auto i = uniform(0, static_cast<uint32_t>(live_.size() - 1));
        Id id = live_[i].id;
        live_[i] = live_.back();
        live_.pop_back();
        return {0, id, 0, 0, 0, MessageType::Cancel, Side::Bid, OrderType::Limit, TimeInForce::GTC};
    }

    Message modify() {
        if (live_.empty())
            return add();

        const auto& order = live_[uniform(0, static_cast<uint32_t>(live_.size() - 1))];
        return {0,
                order.id,
                0,
                uniform(1, 100),
                passivePrice(order.side),
                MessageType::Modify,
                order.side,
                OrderType::Limit,
                TimeInForce::GTC};
    }

public:
    explicit Workload(uint64_t seed) : rng_(seed) {}

    Message next() {
        if (uniform(0, 99) == 0)
            mid_ += uniform(0, 1) ? 1 : -1;

        auto r = uniform(0, 99);
        if (r < 45)
            return add();
        if (r < 85)
            return cancel();
        return modify();
    }

    std::vector<Message> generate(std::size_t n) {
        std::vector<Message> msgs;
        msgs.reserve(n);
        for (std::size_t i = 0; i < n; ++i)
            msgs.push_back(next());
        return msgs;
    }
};
