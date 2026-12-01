#include "world_model/WorldRepository.h"

#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "world_model/FormatError.h"
#include "world_model/SerializerIO.h"
#include "world_model/WorldSerializer.h"
#include "world_model/WorldValidator.h"

namespace worldmodel {

WorldRepository::WorldRepository(std::string directoryPath):
        directoryPath_(std::move(directoryPath)) {}

std::string WorldRepository::loadWorldName(const std::string& path) const {
    try {
        return WorldSerializer().loadFromFile(path).name;
    } catch (const FormatError&) {
        // Muestra el nombre del archivo para que el usuario
        // identifique cual no se puede abrir.
        return std::filesystem::path(path).stem().string();
    }
}

std::vector<WorldName> WorldRepository::listWorlds() const {
    if (!std::filesystem::is_directory(directoryPath_)) {
        return {};
    }
    std::vector<WorldName> worlds;
    for (const std::string& path: SerializerIO().tomlFilesIn(directoryPath_)) {
        worlds.push_back(loadWorldName(path));
    }
    return worlds;
}

bool WorldRepository::exists(const std::string& name) const {
    return std::filesystem::exists(filePathFor(name));
}

World WorldRepository::load(const std::string& name) const {
    if (!rules_.isValidWorldName(name)) {
        throw FormatError(FormatErrorKind::InvalidValue, "name");
    }
    return WorldSerializer().loadFromFile(filePathFor(name));
}

std::string WorldRepository::filePathFor(const std::string& name) const {
    return (std::filesystem::path(directoryPath_) / (name + ".toml")).string();
}

std::string WorldRepository::minimapDirFor(const std::string& name) const {
    return (std::filesystem::path(directoryPath_) / (name + "_minimaps")).string();
}

std::string WorldRepository::minimapPathFor(const std::string& name,
                                            const std::string& mapId) const {
    return (std::filesystem::path(minimapDirFor(name)) / (mapId + ".png")).string();
}

bool WorldRepository::prepareMinimapsDir(const World& world) const {
    const std::filesystem::path dir(minimapDirFor(world.name));
    std::error_code error;
    std::filesystem::create_directories(dir, error);
    if (error) {
        return false;
    }
    for (const auto& entry: std::filesystem::directory_iterator(dir, error)) {
        if (error) {
            return false;
        }
        if (!entry.is_regular_file() || entry.path().extension() != ".png") {
            continue;
        }
        const std::string mapId = entry.path().stem().string();
        if (world.maps.find(mapId) == world.maps.end()) {
            std::filesystem::remove(entry.path(), error);
            if (error) {
                return false;
            }
        }
    }
    return true;
}

std::vector<ValidationIssue> WorldRepository::saveIfValid(const World& world) const {
    const std::vector<ValidationIssue> issues = WorldValidator().validate(world);
    if (!issues.empty()) {
        return issues;
    }
    std::error_code error;
    std::filesystem::create_directories(directoryPath_, error);
    if (error) {
        throw FormatError(FormatErrorKind::UnwritableOutput, directoryPath_);
    }
    WorldSerializer().saveToFile(world, filePathFor(world.name));
    return {};
}

}  // namespace worldmodel
