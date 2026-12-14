#pragma once
#include <array>
#include <atomic>
#include <optional>

template <typename T, std::size_t Cap>
class SPSCRingBuff {
private:
    std::array<T, Cap> buff_;
    alignas(64) std::atomic<std::size_t> head_ = 0;
    alignas(64) std::atomic<std::size_t> tail_ = 0;
    static constexpr std::size_t kMask_ = Cap - 1;

public:
    bool push(const T& data) {
        auto t = tail_.load(std::memory_order_relaxed);
        auto next = (t + 1) & kMask_;
        if (next == head_.load(std::memory_order_acquire))
            return false;
        buff_[t] = data;
        tail_.store(next, std::memory_order_release);
        return true;
    }

    std::optional<T> pop() {
        auto h = head_.load(std::memory_order_relaxed);
        if (h == tail_.load(std::memory_order_acquire))
            return std::nullopt;

        auto out = buff_[h];
        head_.store((h + 1) & kMask_, std::memory_order_release);
        return out;
    }
};