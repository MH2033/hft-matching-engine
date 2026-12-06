#pragma once

#include <optional>
#include <stop_token>
#include <thread>

#include "message.hpp"
#include "order_book.hpp"
#include "spsc_ring_buff.hpp"

class Dispatcher {
private:
    OrderBook book_;
    SPSCRingBuff<Message, 1024> message_queue_;
    SPSCRingBuff<ExecReport, 1024> report_queue_;
    uint64_t next_seq_ = 0;
    std::jthread engine_;

    void run(std::stop_token st);
    void handle(const Message& msg);
    void report(const OrderResult& result, uint64_t seq);

public:
    Dispatcher();

    bool submit(Message msg);
    std::optional<ExecReport> poll();
};
