#include "rate_limiter.h"

#include <stdexcept>

RateLimiter::RateLimiter(int maxRequests) : maxRequests(maxRequests) {
    if (maxRequests <= 0) {
        throw std::invalid_argument("maxRequests must be greater than 0");
    }
}

bool RateLimiter::allowRequest() {
    std::lock_guard<std::mutex> lock(mtx);
    auto now = Clock::now();

    // remove requests older than 1 second
    while (!timestamps.empty() && now - timestamps.front() >= std::chrono::seconds(1)) {
        timestamps.pop_front();
    }

    if (timestamps.size() < static_cast<size_t>(maxRequests)) {
        timestamps.push_back(now);
        return true;
    }
    return false;
}
