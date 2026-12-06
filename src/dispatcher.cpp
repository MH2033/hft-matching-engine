#include "dispatcher.hpp"

#include <immintrin.h>
#include <pthread.h>

Dispatcher::Dispatcher() : engine_([this](std::stop_token st) { run(st); }) {}

bool Dispatcher::submit(Message msg) {
    msg.seq = next_seq_;
    if (!message_queue_.push(msg))
        return false;
    ++next_seq_;
    return true;
}

std::optional<ExecReport> Dispatcher::poll() {
    return report_queue_.pop();
}

void Dispatcher::run(std::stop_token st) {
    pthread_setname_np(pthread_self(), "engine");

    while (!st.stop_requested()) {
        if (auto msg = message_queue_.pop())
            handle(*msg);
        else
            _mm_pause();
    }

    while (auto msg = message_queue_.pop())
        handle(*msg);
}

void Dispatcher::handle(const Message& msg) {
    switch (msg.type) {
        case MessageType::Add:
            report(book_.addOrder(std::make_shared<Order>(msg.order_id,
                                                          msg.owner,
                                                          msg.side,
                                                          msg.quantity,
                                                          msg.price,
                                                          msg.order_type,
                                                          msg.tif)),
                   msg.seq);
            break;
        case MessageType::Cancel:
            report(book_.cancelOrder(msg.order_id), msg.seq);
            break;
        case MessageType::Modify:
            report(book_.modifyOrder(msg.order_id, msg.price, msg.quantity), msg.seq);
            break;
    }
}

void Dispatcher::report(const OrderResult& result, uint64_t seq) {
    auto send = [this](const ExecReport& r) {
        while (!report_queue_.push(r))
            _mm_pause();
    };

    for (const auto& trade : result.trades)
        send({seq, trade, ReportType::Fill, result.status});
    send({seq, {}, ReportType::Ack, result.status});
}
