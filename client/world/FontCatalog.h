#pragma once

#include <map>
#include <string>

namespace world {

struct FontCatalog {
    std::string file;
    int size = 0;

    std::map<std::string, std::string> faces;

    explicit FontCatalog(const std::string& path);

    const std::string& fileFor(const std::string& face) const;
};

}  // namespace world
