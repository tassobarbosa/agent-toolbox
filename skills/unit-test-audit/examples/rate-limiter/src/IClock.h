#pragma once

#include <chrono>

namespace ratelimit {

class IClock {
public:
    virtual ~IClock() = default;

    // Monotonic time since an arbitrary epoch.
    virtual std::chrono::milliseconds Now() const = 0;
};

} // namespace ratelimit
