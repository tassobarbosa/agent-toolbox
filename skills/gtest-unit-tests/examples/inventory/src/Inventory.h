#pragma once

#include "IStorage.h"
#include "Item.h"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

namespace inventory {

class CapacityExceeded : public std::length_error {
public:
    using std::length_error::length_error;
};

// Bounded in-memory collection of items keyed by id, persisted through IStorage.
class Inventory {
public:
    // Throws std::invalid_argument when capacity is 0.
    Inventory(IStorage& storage, std::size_t capacity);

    // Adds an item. If an item with the same id exists, its quantity is increased instead.
    // Throws std::invalid_argument when name is empty or quantity <= 0.
    // Throws CapacityExceeded when the inventory is full and the id is new.
    // Strong exception guarantee.
    void Add(Item item);

    // Returns false when no item with that id exists.
    bool Remove(ItemId id);

    std::optional<Item> Find(ItemId id) const;

    // Writes every item to storage, then flushes. Returns the number of successful writes.
    // Does not touch storage when the inventory is empty.
    std::size_t Save();

    // Reads an item from storage; when found it is added to the inventory and returned.
    // Throws CapacityExceeded when the item is found but the inventory is full.
    std::optional<Item> Load(ItemId id);

    std::size_t Count() const noexcept;
    bool IsFull() const noexcept;

private:
    std::vector<Item>::iterator FindById(ItemId id);

    IStorage& storage_;
    std::size_t capacity_;
    std::vector<Item> items_;
};

} // namespace inventory
