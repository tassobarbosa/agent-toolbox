#pragma once

#include "IClock.h"

#include <chrono>

namespace ratelimit {

// IClock backed by std::chrono::steady_clock.
class SystemClock : public IClock {
public:
    std::chrono::milliseconds Now() const override {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch());
    }
};

} // namespace ratelimit
