#include "Inventory.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "MockStorage.h"

#include <climits>
#include <cstddef>
#include <optional>
#include <stdexcept>

namespace inventory {
namespace {

using ::testing::_;
using ::testing::Eq;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Optional;
using ::testing::Return;

constexpr std::size_t kCapacity = 3;
constexpr ItemId kAppleId = 1;
constexpr ItemId kPearId = 2;
constexpr ItemId kUnknownId = 999;

MATCHER_P(ItemWithId, id, "") { return arg.id == id; }

Item MakeItem(ItemId id, int quantity = 1) {
    return Item{id, "item-" + std::to_string(id), quantity};
}

// Ids start at 100 so they never collide with the named ids above.
void AddDistinctItems(Inventory& target, std::size_t count) {
    for (ItemId id = 100; id < 100 + count; ++id) {
        target.Add(MakeItem(id));
    }
}

class InventoryTest : public ::testing::Test {
protected:
    NiceMock<MockStorage> mockStorage_;
    Inventory sut_{mockStorage_, kCapacity};

    void SetUp() override {
        ON_CALL(mockStorage_, Write).WillByDefault(Return(true));
        ON_CALL(mockStorage_, Read).WillByDefault(Return(std::nullopt));
    }

    void FillToCapacity() { AddDistinctItems(sut_, kCapacity); }
};

// --- Construct ---------------------------------------------------------------

TEST_F(InventoryTest, ConstructWithZeroCapacityThrowsInvalidArgument) {
    NiceMock<MockStorage> storage;

    EXPECT_THROW(Inventory(storage, 0), std::invalid_argument);
}

TEST_F(InventoryTest, ConstructWithPositiveCapacityStartsEmpty) {
    EXPECT_EQ(0u, sut_.Count());
    EXPECT_FALSE(sut_.IsFull());
}

// --- Add ---------------------------------------------------------------------

TEST_F(InventoryTest, AddWithValidItemIncrementsCount) {
    sut_.Add(MakeItem(kAppleId));

    EXPECT_EQ(1u, sut_.Count());
}

TEST_F(InventoryTest, AddWithValidItemMakesItemFindable) {
    const Item apple = MakeItem(kAppleId, 5);

    sut_.Add(apple);

    EXPECT_THAT(sut_.Find(kAppleId), Optional(Eq(apple)));
}

TEST_F(InventoryTest, AddWithEmptyNameThrowsInvalidArgument) {
    const Item nameless{kAppleId, "", 1};

    EXPECT_THROW(sut_.Add(nameless), std::invalid_argument);
}

TEST_F(InventoryTest, AddWithEmptyNameLeavesCountUnchanged) {
    const Item nameless{kAppleId, "", 1};

    EXPECT_ANY_THROW(sut_.Add(nameless));

    EXPECT_EQ(0u, sut_.Count());
}

TEST_F(InventoryTest, AddWithDuplicateIdMergesQuantity) {
    sut_.Add(MakeItem(kAppleId, 2));

    sut_.Add(MakeItem(kAppleId, 3));

    EXPECT_THAT(sut_.Find(kAppleId), Optional(ItemWithId(kAppleId)));
    EXPECT_EQ(5, sut_.Find(kAppleId)->quantity);
}

TEST_F(InventoryTest, AddWithDuplicateIdDoesNotIncreaseCount) {
    sut_.Add(MakeItem(kAppleId));

    sut_.Add(MakeItem(kAppleId));

    EXPECT_EQ(1u, sut_.Count());
}

TEST_F(InventoryTest, AddUpToCapacityMakesIsFullTrue) {
    FillToCapacity();

    EXPECT_TRUE(sut_.IsFull());
}

// --- Remove ------------------------------------------------------------------

TEST_F(InventoryTest, RemoveWithKnownIdReturnsTrue) {
    sut_.Add(MakeItem(kAppleId));

    const bool removed = sut_.Remove(kAppleId);

    EXPECT_TRUE(removed);
}

TEST_F(InventoryTest, RemoveWithKnownIdMakesItemNotFindable) {
    sut_.Add(MakeItem(kAppleId));

    sut_.Remove(kAppleId);

    EXPECT_EQ(std::nullopt, sut_.Find(kAppleId));
}

TEST_F(InventoryTest, RemoveWithKnownIdLeavesOtherItemsIntact) {
    sut_.Add(MakeItem(kAppleId));
    sut_.Add(MakeItem(kPearId));

    sut_.Remove(kAppleId);

    EXPECT_THAT(sut_.Find(kPearId), Optional(ItemWithId(kPearId)));
}

TEST_F(InventoryTest, RemoveWithUnknownIdReturnsFalse) {
    const bool removed = sut_.Remove(kUnknownId);

    EXPECT_FALSE(removed);
}

TEST_F(InventoryTest, RemoveWithUnknownIdLeavesCountUnchanged) {
    sut_.Add(MakeItem(kAppleId));

    sut_.Remove(kUnknownId);

    EXPECT_EQ(1u, sut_.Count());
}

// --- Find --------------------------------------------------------------------

TEST_F(InventoryTest, FindWhenEmptyReturnsNullopt) {
    EXPECT_EQ(std::nullopt, sut_.Find(kAppleId));
}

TEST_F(InventoryTest, FindWithUnknownIdReturnsNullopt) {
    sut_.Add(MakeItem(kAppleId));

    EXPECT_EQ(std::nullopt, sut_.Find(kUnknownId));
}

// --- Save --------------------------------------------------------------------

TEST_F(InventoryTest, SaveWhenEmptyReturnsZero) {
    const std::size_t written = sut_.Save();

    EXPECT_EQ(0u, written);
}

TEST_F(InventoryTest, SaveWhenEmptyDoesNotTouchStorage) {
    EXPECT_CALL(mockStorage_, Write).Times(0);
    EXPECT_CALL(mockStorage_, Flush).Times(0);

    sut_.Save();
}

TEST_F(InventoryTest, SaveWithItemsWritesEachItemOnce) {
    sut_.Add(MakeItem(kAppleId));
    sut_.Add(MakeItem(kPearId));
    EXPECT_CALL(mockStorage_, Write(ItemWithId(kAppleId))).Times(1);
    EXPECT_CALL(mockStorage_, Write(ItemWithId(kPearId))).Times(1);

    sut_.Save();
}

TEST_F(InventoryTest, SaveWithItemsReturnsNumberOfItems) {
    sut_.Add(MakeItem(kAppleId));
    sut_.Add(MakeItem(kPearId));

    const std::size_t written = sut_.Save();

    EXPECT_EQ(2u, written);
}

TEST_F(InventoryTest, SaveWithItemsFlushesAfterWrites) {
    sut_.Add(MakeItem(kAppleId));
    InSequence seq;
    EXPECT_CALL(mockStorage_, Write(_));
    EXPECT_CALL(mockStorage_, Flush());

    sut_.Save();
}

TEST_F(InventoryTest, SaveWhenWriteFailsCountsOnlySuccessfulWrites) {
    sut_.Add(MakeItem(kAppleId));
    sut_.Add(MakeItem(kPearId));
    ON_CALL(mockStorage_, Write(ItemWithId(kAppleId))).WillByDefault(Return(false));

    const std::size_t written = sut_.Save();

    EXPECT_EQ(1u, written);
}

TEST_F(InventoryTest, SaveWhenWriteFailsStillFlushes) {
    sut_.Add(MakeItem(kAppleId));
    ON_CALL(mockStorage_, Write).WillByDefault(Return(false));
    EXPECT_CALL(mockStorage_, Flush).Times(1);

    sut_.Save();
}

// --- Load --------------------------------------------------------------------

TEST_F(InventoryTest, LoadWhenStorageHasItemReturnsIt) {
    const Item stored = MakeItem(kAppleId, 7);
    ON_CALL(mockStorage_, Read(kAppleId)).WillByDefault(Return(stored));

    const auto result = sut_.Load(kAppleId);

    EXPECT_THAT(result, Optional(Eq(stored)));
}

TEST_F(InventoryTest, LoadWhenStorageHasItemAddsItToInventory) {
    ON_CALL(mockStorage_, Read(kAppleId)).WillByDefault(Return(MakeItem(kAppleId)));

    sut_.Load(kAppleId);

    EXPECT_THAT(sut_.Find(kAppleId), Optional(ItemWithId(kAppleId)));
}

TEST_F(InventoryTest, LoadWhenStorageMissingItemReturnsNullopt) {
    const auto result = sut_.Load(kUnknownId);

    EXPECT_EQ(std::nullopt, result);
}

TEST_F(InventoryTest, LoadWhenStorageMissingItemLeavesCountUnchanged) {
    sut_.Load(kUnknownId);

    EXPECT_EQ(0u, sut_.Count());
}

TEST_F(InventoryTest, LoadReadsRequestedIdFromStorage) {
    EXPECT_CALL(mockStorage_, Read(kPearId)).WillOnce(Return(std::nullopt));

    sut_.Load(kPearId);
}

// --- Behaviour when full -----------------------------------------------------
// Separate fixture: several tests share a non-trivial precondition.

class InventoryWhenFullTest : public InventoryTest {
protected:
    void SetUp() override {
        InventoryTest::SetUp();
        FillToCapacity();
    }
};

TEST_F(InventoryWhenFullTest, AddWithNewIdThrowsCapacityExceeded) {
    EXPECT_THROW(sut_.Add(MakeItem(kAppleId)), CapacityExceeded);
}

TEST_F(InventoryWhenFullTest, AddWithNewIdLeavesCountUnchanged) {
    EXPECT_ANY_THROW(sut_.Add(MakeItem(kAppleId)));

    EXPECT_EQ(kCapacity, sut_.Count());
}

TEST_F(InventoryWhenFullTest, AddWithExistingIdMergesWithoutThrowing) {
    const ItemId existingId = 100;

    sut_.Add(MakeItem(existingId, 4));

    EXPECT_EQ(5, sut_.Find(existingId)->quantity);
}

TEST_F(InventoryWhenFullTest, LoadWhenStorageHasNewItemThrowsCapacityExceeded) {
    ON_CALL(mockStorage_, Read(kAppleId)).WillByDefault(Return(MakeItem(kAppleId)));

    EXPECT_THROW(sut_.Load(kAppleId), CapacityExceeded);
}

TEST_F(InventoryWhenFullTest, RemoveThenAddSucceeds) {
    sut_.Remove(100);

    sut_.Add(MakeItem(kAppleId));

    EXPECT_THAT(sut_.Find(kAppleId), Optional(ItemWithId(kAppleId)));
}

// --- Parameterised: invalid quantities ---------------------------------------

class InventoryQuantityParamTest : public InventoryTest,
                                   public ::testing::WithParamInterface<int> {};

TEST_P(InventoryQuantityParamTest, AddWithNonPositiveQuantityThrowsInvalidArgument) {
    const Item item = MakeItem(kAppleId, GetParam());

    EXPECT_THROW(sut_.Add(item), std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(NonPositiveQuantities, InventoryQuantityParamTest,
                         ::testing::Values(0, -1, INT_MIN));

// --- Parameterised: capacity boundaries --------------------------------------

class InventoryCapacityParamTest : public ::testing::TestWithParam<std::size_t> {
protected:
    NiceMock<MockStorage> mockStorage_;
};

TEST_P(InventoryCapacityParamTest, IsFullAfterAddingCapacityItemsReturnsTrue) {
    const std::size_t capacity = GetParam();
    Inventory sut{mockStorage_, capacity};
    AddDistinctItems(sut, capacity);

    EXPECT_TRUE(sut.IsFull());
}

TEST_P(InventoryCapacityParamTest, IsFullAfterAddingOneLessThanCapacityReturnsFalse) {
    const std::size_t capacity = GetParam();
    Inventory sut{mockStorage_, capacity};
    AddDistinctItems(sut, capacity - 1);

    EXPECT_FALSE(sut.IsFull());
}

INSTANTIATE_TEST_SUITE_P(Capacities, InventoryCapacityParamTest,
                         ::testing::Values(std::size_t{1}, std::size_t{2}, std::size_t{64}));

} // namespace
} // namespace inventory
