#pragma once

#include "IStorage.h"

#include <gmock/gmock.h>

namespace inventory {

class MockStorage : public IStorage {
public:
    MOCK_METHOD(bool, Write, (const Item& item), (override));
    MOCK_METHOD(std::optional<Item>, Read, (ItemId id), (const, override));
    MOCK_METHOD(void, Flush, (), (override));
};

} // namespace inventory
