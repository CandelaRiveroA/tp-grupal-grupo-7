#pragma once

#include <QImage>
#include <QStringList>
#include <optional>
#include <set>

#include "world_model/Map.h"

class TilesetCache;

namespace worldmodel {
struct World;
class WorldRepository;
}  // namespace worldmodel

// Renderiza y guarda un PNG por cada mapa del mundo usando las rutas de WorldRepository.
class MinimapGenerator {
public:
    MinimapGenerator();

    // Devuelve los mapas que fallaron (vacio = todo ok) o nullopt si no se pudo preparar la
    // carpeta.
    std::optional<QStringList> generate(const worldmodel::World& world,
                                        const TilesetCache& tilesets,
                                        const worldmodel::WorldRepository& worlds) const;

private:
    static QImage renderMap(const worldmodel::Map& map, const TilesetCache& tilesets);

    std::set<worldmodel::MapKind> minimapKinds_;
};
