#include "Inventory.h"

#include <algorithm>
#include <utility>

namespace inventory {

Inventory::Inventory(IStorage& storage, std::size_t capacity)
    : storage_(storage), capacity_(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument("Inventory capacity must be greater than zero");
    }
    items_.reserve(capacity);
}

void Inventory::Add(Item item) {
    if (item.name.empty()) {
        throw std::invalid_argument("Item name must not be empty");
    }
    if (item.quantity <= 0) {
        throw std::invalid_argument("Item quantity must be positive");
    }

    if (auto existing = FindById(item.id); existing != items_.end()) {
        existing->quantity += item.quantity;
        return;
    }
    if (IsFull()) {
        throw CapacityExceeded("Inventory is full");
    }
    items_.push_back(std::move(item));
}

bool Inventory::Remove(ItemId id) {
    auto it = FindById(id);
    if (it == items_.end()) {
        return false;
    }
    items_.erase(it);
    return true;
}

std::optional<Item> Inventory::Find(ItemId id) const {
    auto it = std::find_if(items_.begin(), items_.end(),
                           [id](const Item& item) { return item.id == id; });
    if (it == items_.end()) {
        return std::nullopt;
    }
    return *it;
}

std::size_t Inventory::Save() {
    if (items_.empty()) {
        return 0;
    }
    std::size_t written = 0;
    for (const Item& item : items_) {
        if (storage_.Write(item)) {
            ++written;
        }
    }
    storage_.Flush();
    return written;
}

std::optional<Item> Inventory::Load(ItemId id) {
    auto item = storage_.Read(id);
    if (item.has_value()) {
        Add(*item);
    }
    return item;
}

std::size_t Inventory::Count() const noexcept {
    return items_.size();
}

bool Inventory::IsFull() const noexcept {
    return items_.size() >= capacity_;
}

std::vector<Item>::iterator Inventory::FindById(ItemId id) {
    return std::find_if(items_.begin(), items_.end(),
                        [id](const Item& item) { return item.id == id; });
}

} // namespace inventory
