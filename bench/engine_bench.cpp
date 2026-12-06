#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <print>
#include <vector>

#include "dispatcher.hpp"
#include "workload.hpp"

using Clock = std::chrono::steady_clock;

namespace {

int64_t nanos(Clock::duration d) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();
}

void throughput(const std::vector<Message>& msgs) {
    Dispatcher d;
    std::size_t acks = 0;
    auto drain = [&] {
        while (auto r = d.poll())
            if (r->type == ReportType::Ack)
                ++acks;
    };

    auto start = Clock::now();
    for (const auto& msg : msgs)
        while (!d.submit(msg))
            drain();
    while (acks < msgs.size())
        drain();
    double secs = std::chrono::duration<double>(Clock::now() - start).count();

    std::println("throughput: {:.2f} M msgs/s ({} msgs in {:.3f} s)",
                 static_cast<double>(msgs.size()) / secs / 1e6,
                 msgs.size(),
                 secs);
}

void latency(const std::vector<Message>& msgs, int64_t rate) {
    Dispatcher d;
    auto interval = std::chrono::nanoseconds(1'000'000'000 / rate);
    std::vector<Clock::time_point> sched(msgs.size());
    std::vector<int64_t> lat(msgs.size());
    std::size_t acks = 0;
    auto drain = [&] {
        while (auto r = d.poll()) {
            if (r->type != ReportType::Ack)
                continue;
            lat[r->seq] = nanos(Clock::now() - sched[r->seq]);
            ++acks;
        }
    };

    auto start = Clock::now();
    for (std::size_t i = 0; i < msgs.size(); ++i) {
        sched[i] = start + interval * static_cast<int64_t>(i);
        while (Clock::now() < sched[i])
            drain();
        while (!d.submit(msgs[i]))
            drain();
    }
    while (acks < msgs.size())
        drain();

    std::vector<int64_t> v(lat.begin() + static_cast<std::ptrdiff_t>(lat.size() / 10), lat.end());
    std::ranges::sort(v);
    auto pct = [&](double p) { return v[static_cast<std::size_t>(p * static_cast<double>(v.size() - 1))]; };

    std::println("latency @ {} msgs/s, submit -> ack (ns), first 10% skipped as warmup:", rate);
    std::println("  p50 {}  p90 {}  p99 {}  p99.9 {}  p99.99 {}  max {}",
                 pct(0.5),
                 pct(0.9),
                 pct(0.99),
                 pct(0.999),
                 pct(0.9999),
                 v.back());
}

}  // namespace

int main(int argc, char** argv) {
    std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2'000'000;
    int64_t rate = argc > 2 ? std::strtoll(argv[2], nullptr, 10) : 1'000'000;

    auto msgs = Workload(42).generate(n);
    throughput(msgs);
    latency(msgs, rate);
}
