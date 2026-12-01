#pragma once

#include <optional>

namespace game {

class ValueChangeCue {
public:
    bool update(int value);

private:
    std::optional<int> seen_;
};

}  // namespace game
