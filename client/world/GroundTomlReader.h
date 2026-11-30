#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "toml/TomlDocument.h"
#include "world/GroundCatalog.h"
#include "world/TomlPath.h"

namespace world {

// Traduce ground.toml a un GroundCatalog (datos puros).
// Mismo patrón que CropTomlReader / ResourceTomlReader: clase propia,
// métodos de instancia, claves como constantes (en el .cpp), sin
// funciones libres ni helpers static.
class GroundTomlReader {
public:
    explicit GroundTomlReader(const tomlcfg::TomlDocument& doc);

    GroundCatalog read() const;

private:
    // Nombre de tabla del TOML -> consecuencia (tabla, no switch §4).
    // nullptr si el nombre no es una consecuencia conocida.
    const GroundConsequence* consequenceFor(const std::string& name) const;

    // Nombre de pieza del TOML -> máscara de vecinos (tabla, no switch
    // §4). nullptr si el nombre no es una pieza conocida.
    const std::uint8_t* maskFor(const std::string& role) const;

    SpriteVisual readSprite(const std::string& sheet, int cellWidth, int cellHeight,
                            const std::string& cellPath) const;

    // Opcionales del sprite de una consecuencia: `block` (bloque de
    // celdas), `tint` (recoloreo) y `drawn` (tamaño en el mapa). Todo
    // validado: lanza ConfigError(InvalidValue, clave) si no cumple.
    void readSpriteExtras(const std::string& base, SpriteVisual& sprite) const;

    // Lee `[ground.<n>.tiles]`: pieza -> variantes de sprite. Si la
    // tabla no está, la consecuencia se dibuja con su sprite simple.
    void readPieces(const std::string& tilesPath, const std::string& sheet, int cellWidth,
                    int cellHeight, GroundVisual& visual) const;

    const tomlcfg::TomlDocument& doc_;

    // Consecuencia lógica -> tabla del TOML que la describe.
    struct GroundBinding {
        GroundConsequence consequence;
        const char* tableKey;
    };

    // Pieza del auto-tiling -> máscara de vecinos que la corresponde. El
    // nombre describe la POSICIÓN de la pieza dentro de la zona armada y la
    // máscara son sus vecinos presentes en el parche (kNeighbor*): por
    // ejemplo `h_left` es la punta izquierda de una fila horizontal (solo
    // tiene vecino al este) y `corner_top_left` la esquina superior
    // izquierda de una zona (vecinos al este y al sur). Sumar una pieza
    // nueva = una entrada acá + su celda en el TOML (§4: tabla, no switch).
    struct PieceBinding {
        const char* role;
        std::uint8_t mask;
    };

    std::array<GroundBinding, 3> groundBindings_;

    std::array<PieceBinding, 16> pieceBindings_;
    // Paths de clave y validación de enteros (compartido por los readers).
    TomlPath path_;
};

}  // namespace world
