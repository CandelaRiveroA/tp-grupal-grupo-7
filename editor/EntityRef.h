#pragma once

#include <cstddef>

enum class EntityKind { Object, Marker, Portal };

// Referencia a una entidad del mapa activo: su tipo y su indice en la lista correspondiente.
struct EntityRef {
    EntityKind kind = EntityKind::Object;
    std::size_t index = 0;

    bool operator==(const EntityRef&) const = default;
};
