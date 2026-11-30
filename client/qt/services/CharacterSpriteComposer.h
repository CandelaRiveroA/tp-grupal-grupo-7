#pragma once

#include <QColor>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <cstdint>
#include <map>
#include <vector>

#include "qt/services/CharacterLayerSource.h"
#include "qt/util/CharacterLayers.h"

namespace world {
class CharacterCatalog;
struct CharacterPalettes;
}  // namespace world

// Catalogo con las hojas reales de Stardew: arma al construirse todas las variantes
// en un lienzo de 32x48. Cuerpo y brazos salen de characters.toml, como en SDL.
class CharacterSpriteComposer: public CharacterLayerSource {
    Q_OBJECT

public:
    CharacterSpriteComposer(const world::CharacterCatalog& characters,
                            const world::CharacterPalettes& palettes, QObject* parent = nullptr);

    QSize canvasSize() const override;
    std::uint8_t count(CharacterLayer layer) const override;
    QPixmap layerPixmap(CharacterLayer layer, const CharacterAppearance& appearance) const override;

private:
    struct SleevePixel {
        QPoint at;
        int tone = 0;
    };

    struct BuildContext;

    std::map<CharacterLayer, std::vector<QPixmap>> layers_;
    std::map<CharacterLayer, std::vector<QColor>> tintColors_;
    // Capa dibujable -> capa de color que la tiñe.
    std::map<CharacterLayer, CharacterLayer> tints_;
    CharacterLayers fields_;

    QColor tintColor(CharacterLayer layer, std::uint8_t index) const;
    QPixmap tinted(const QPixmap& sprite, const QColor& color) const;
    void readPose(const world::CharacterCatalog& characters, BuildContext& context) const;
    void readSleeve(BuildContext& context) const;
    void build(const world::CharacterCatalog& characters, const world::CharacterPalettes& palettes);
    void buildSkin(const BuildContext& context);
    void buildPants(const BuildContext& context);
    void buildPantsColor(const world::CharacterPalettes& palettes);
    void buildShirt(const BuildContext& context);
    void buildEyes(const BuildContext& context, const world::CharacterPalettes& palettes);
    void buildAccessory(const BuildContext& context);
    void buildHairColor(const world::CharacterPalettes& palettes);
    void buildHair(const BuildContext& context);

    QImage blankCanvas() const;
    bool isDyeable(const QImage& cell) const;
    QPixmap placed(const QImage& piece, const QPoint& at) const;
    QPoint armsOrigin(const BuildContext& context) const;
};
