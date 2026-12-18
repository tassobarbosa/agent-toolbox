#include "RateLimiter.h"

#include <algorithm>
#include <stdexcept>

namespace ratelimit {

RateLimiter::RateLimiter(const IClock& clock, int capacity,
                         std::chrono::milliseconds refillInterval)
    : clock_(clock),
      capacity_(capacity),
      refillInterval_(refillInterval),
      tokens_(capacity),
      lastRefill_(clock.Now()) {
    if (capacity < 1) {
        throw std::invalid_argument("capacity must be at least 1");
    }
    if (refillInterval <= std::chrono::milliseconds::zero()) {
        throw std::invalid_argument("refillInterval must be positive");
    }
}

bool RateLimiter::TryAcquire(int tokens) {
    if (tokens < 1) {
        throw std::invalid_argument("tokens must be at least 1");
    }

    const int gained = Gained();
    tokens_ = std::min(capacity_, tokens_ + gained);
    lastRefill_ += gained * refillInterval_;

    if (tokens > tokens_) {
        return false;
    }
    tokens_ -= tokens;
    return true;
}

int RateLimiter::Available() const {
    return std::min(capacity_, tokens_ + Gained());
}

void RateLimiter::Reset() {
    tokens_ = capacity_;
    lastRefill_ = clock_.Now();
}

int RateLimiter::Gained() const {
    return static_cast<int>((clock_.Now() - lastRefill_) / refillInterval_);
}

} // namespace ratelimit
