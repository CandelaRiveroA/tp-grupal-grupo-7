#pragma once

#include <map>
#include <optional>
#include <string>

#include "world/CreatureCatalog.h"

namespace world {

class CreatureKindNames {
public:
    CreatureKindNames();

    std::optional<CreatureKind> find(const std::string& name) const;
    const std::map<std::string, CreatureKind>& entries() const;

private:
    std::map<std::string, CreatureKind> creatures_;
};

}  // namespace world
