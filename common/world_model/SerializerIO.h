#pragma once

#include <string>
#include <vector>

#include "toml/TomlDocument.h"
#include "world_model/FormatError.h"

namespace worldmodel {

// Parte comun de los serializers: parsea con el reader elegido y escribe
// texto a disco reportando UnwritableOutput.
class SerializerIO {
public:
    template <typename Value, typename Reader>
    static Value load(const std::string& content, tomlcfg::TomlDocument::Source source) {
        try {
            const tomlcfg::TomlDocument doc(content, source);
            return Reader(doc).read();
        } catch (const tomlcfg::TomlError& error) {
            // Los FormatError semanticos se propagan tal cual.
            throw FormatError(error);
        }
    }

    void save(const std::string& text, const std::string& path) const;

    // Rutas .toml ordenadas del directorio (o UnreadableInput si no se lee).
    std::vector<std::string> tomlFilesIn(const std::string& directory) const;
};

}  // namespace worldmodel
