#pragma once

namespace worldmodel {

struct TilePos {
    int column = 0;
    int row = 0;

    bool operator==(const TilePos& other) const = default;
    // Orden por fila y despues por columna (no el orden de los campos).
    bool operator<(const TilePos& other) const;
};

struct TileRect {
    TilePos origin;
    int width = 1;
    int height = 1;

    bool contains(TilePos cell) const;
    bool intersects(const TileRect& other) const;
    // Cercania de Chebyshev a la huella rectangular, incluido su interior.
    bool withinRange(TilePos point, int ring) const;
};

}  // namespace worldmodel
