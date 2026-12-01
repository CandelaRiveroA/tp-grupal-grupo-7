#pragma once

#include <map>
#include <optional>
#include <string>

#include "world/ItemKind.h"

namespace world {

class ContentIds {
public:
    ContentIds();

    const std::string* find(ItemKind kind) const;

    std::optional<ItemKind> itemKindFor(const std::string& contentId) const;

    const std::map<ItemKind, std::string>& itemEntries() const;

private:
    std::map<ItemKind, std::string> items_;
};

}  // namespace world
