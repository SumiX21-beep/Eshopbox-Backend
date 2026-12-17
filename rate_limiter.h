#pragma once

#include <chrono>
#include <deque>
#include <mutex>

class RateLimiter {
public:
    explicit RateLimiter(int maxRequests);

    bool allowRequest();

private:
    using Clock = std::chrono::steady_clock;

    int maxRequests;
    std::deque<Clock::time_point> timestamps;
    std::mutex mtx;
};
