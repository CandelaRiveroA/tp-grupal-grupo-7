#pragma once

#include <map>
#include <string>

#include "world/CharacterAppearance.h"

namespace world {

class ActionNames {
public:
    ActionNames();

    const ActionKind* find(const std::string& name) const;

    const std::string* nameFor(ActionKind action) const;

    const std::map<std::string, ActionKind>& entries() const;

private:
    std::map<std::string, ActionKind> names_;
};

}  // namespace world
