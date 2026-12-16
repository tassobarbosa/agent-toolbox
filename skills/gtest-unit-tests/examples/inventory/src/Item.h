#pragma once

#include <cstdint>
#include <string>

namespace inventory {

using ItemId = std::uint32_t;

struct Item {
    ItemId id{};
    std::string name;
    int quantity{};

    bool operator==(const Item&) const = default;
};

} // namespace inventory
