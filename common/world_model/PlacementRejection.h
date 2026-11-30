#pragma once

#include <optional>
#include <string>

#include "world_model/Marker.h"

namespace worldmodel {

// Motivo por el que una regla de colocacion rechaza una edicion.
enum class RejectionKind {
    ObjectOutsideMap,
    PortalOutsideMap,
    MarkerOutsideMap,
    MarkerNeedsWalkable,
    MarkerNotAllowed,
    HostMapOnly,
    CabinLimit,
};

// Rechazo de colocacion: categoria + datos crudos; el texto lo arma la UI.
struct PlacementRejection {
    RejectionKind kind = RejectionKind::ObjectOutsideMap;
    std::optional<MarkerKind> marker;  // marcador rechazado, en rechazos de marcador
    std::string hostMapId;             // mapa anfitrion requerido, en HostMapOnly
};

}  // namespace worldmodel
