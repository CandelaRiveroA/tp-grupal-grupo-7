#pragma once

#include <map>
#include <string>

namespace world {

struct ContentTrait {
    bool droppable = false;
};

class ContentTraits {
public:
    void set(const std::string& contentId, ContentTrait trait);

    const ContentTrait* find(const std::string& contentId) const;

    bool isDroppable(const std::string& contentId) const;

private:
    std::map<std::string, ContentTrait> traits_;
};

}  // namespace world
