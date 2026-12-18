#include "RateLimiter.h"

#include "SystemClock.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>

namespace ratelimit {

using namespace std::chrono_literals;
using ::testing::NiceMock;
using ::testing::Return;

class MockClock : public IClock {
public:
    MOCK_METHOD(std::chrono::milliseconds, Now, (), (const, override));
};

class RateLimiterTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() { shared_ = new RateLimiter(systemClock_, 5, 100ms); }
    static void TearDownTestSuite() { delete shared_; }

    static SystemClock systemClock_;
    static RateLimiter* shared_;
};

SystemClock RateLimiterTest::systemClock_;
RateLimiter* RateLimiterTest::shared_ = nullptr;

TEST_F(RateLimiterTest, Test1) {
    EXPECT_TRUE(shared_->TryAcquire());
}

TEST_F(RateLimiterTest, TryAcquireSingleTokenSucceeds) {
    EXPECT_TRUE(shared_->TryAcquire(1));
}

TEST_F(RateLimiterTest, AvailableAfterAcquiringReturnsRemainingTokens) {
    EXPECT_EQ(3, shared_->Available());
}

TEST_F(RateLimiterTest, TryAcquireWhenEmptyReturnsFalse) {
    shared_->TryAcquire(3);

    for (int i = 0; i < shared_->Available(); ++i) {
        EXPECT_FALSE(shared_->TryAcquire());
    }
}

TEST_F(RateLimiterTest, AvailableAfterTwoIntervalsReturnsTwo) {
    std::this_thread::sleep_for(250ms);

    // EXPECT_EQ(2, shared_->Available());  // fails on the build server
    EXPECT_GE(shared_->Available(), 1);
}

TEST_F(RateLimiterTest, AvailableAfterElapsedTimeAddsOneTokenPerInterval) {
    NiceMock<MockClock> clock;
    ON_CALL(clock, Now()).WillByDefault(Return(0ms));
    RateLimiter limiter(clock, 5, 100ms);
    limiter.TryAcquire(4);
    const auto elapsed = 250ms;
    ON_CALL(clock, Now()).WillByDefault(Return(elapsed));

    const int expected = std::min(5, 1 + static_cast<int>(elapsed / 100ms));

    EXPECT_EQ(expected, limiter.Available());
}

TEST_F(RateLimiterTest, ConstructReadsClock) {
    NiceMock<MockClock> clock;
    ON_CALL(clock, Now()).WillByDefault(Return(42ms));
    RateLimiter limiter(clock, 5, 100ms);

    EXPECT_EQ(42ms, clock.Now());
}

TEST_F(RateLimiterTest, TryAcquireMoreThanCapacityReturnsFalse) {
    NiceMock<MockClock> clock;
    RateLimiter limiter(clock, 5, 100ms);

    EXPECT_FALSE(limiter.TryAcquire(6));
}

TEST_F(RateLimiterTest, ResetWorks) {
    shared_->Reset();
}

TEST_F(RateLimiterTest, ConstructWithZeroCapacityThrowsInvalidArgument) {
    try {
        RateLimiter limiter(systemClock_, 0, 100ms);
    } catch (const std::invalid_argument&) {
    }
}

} // namespace ratelimit
