#pragma once

#include "IClock.h"

#include <chrono>

namespace ratelimit {

// Token bucket: holds at most `capacity` tokens and gains one token per `refillInterval`.
class RateLimiter {
public:
    // Starts full.
    // Throws std::invalid_argument when capacity < 1 or refillInterval <= 0.
    RateLimiter(const IClock& clock, int capacity, std::chrono::milliseconds refillInterval);

    // Takes `tokens` tokens and returns true. Returns false and takes nothing when fewer
    // than `tokens` are available.
    // Throws std::invalid_argument when tokens < 1 or tokens > capacity.
    bool TryAcquire(int tokens = 1);

    // Tokens available now: one is gained per full refillInterval elapsed, never
    // exceeding capacity.
    int Available() const;

    // Refills to capacity.
    void Reset();

private:
    int Gained() const;

    const IClock& clock_;
    int capacity_;
    std::chrono::milliseconds refillInterval_;
    int tokens_;
    std::chrono::milliseconds lastRefill_;
};

} // namespace ratelimit
