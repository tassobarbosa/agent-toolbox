#pragma once

#include "Item.h"

#include <optional>

namespace inventory {

// Persistence boundary. Injected into Inventory so it can be mocked.
class IStorage {
public:
    virtual ~IStorage() = default;

    // Returns false when the item could not be persisted.
    virtual bool Write(const Item& item) = 0;

    // Returns nullopt when no item with that id is stored.
    virtual std::optional<Item> Read(ItemId id) const = 0;

    virtual void Flush() = 0;
};

} // namespace inventory
