#include "sdl/render/PlayerAppearancePainter.h"

#include <algorithm>
#include <cstddef>
#include <string>

#include "core/Constants.h"
#include "game/LocalWorldView.h"
#include "sdl/render/RenderConstants.h"
#include "sdl/render/SheetCache.h"
#include "sdl/render/SpriteSheet.h"
#include "world/CharacterCatalog.h"
#include "world/CharacterLayout.h"
#include "world/CharacterPalettes.h"
#include "world/EntityAppearance.h"
#include "world/PixelBox.h"

namespace sdl {

PlayerAppearancePainter::PlayerAppearancePainter(SdlContext& context, SheetCache& sheets,
                                                 const world::CharacterCatalog& characters,
                                                 const world::CharacterPalettes& palettes):
        sheets_(sheets),
        characters_(characters),
        palettes_(palettes),
        anchorBase_{{world::AppearanceAnchor::Body, [](int, int) { return 0; }},
                    {world::AppearanceAnchor::Head, [](int crown, int) { return crown; }},
                    {world::AppearanceAnchor::Feet, [](int, int feet) { return feet; }}},
        sides_{{world::AppearanceSide::Front, world::AppearanceSide::Back,
                world::AppearanceSide::Side, world::AppearanceSide::Side}},
        composer_(context) {}

void PlayerAppearancePainter::draw(const game::ViewEntity& entity, const world::Pose& pose,
                                   const world::ActionKind action, const int frameIndex,
                                   const SDL2pp::Rect& dest, const Flip flip) const {
    if (dest.w <= 0 || dest.h <= 0 ||
        !compose(entity.kind, entity.facing, entity.appearance, pose, action, frameIndex)) {
        return;
    }
    presentPose(entity.kind, pose, dest, flip);
}

void PlayerAppearancePainter::drawHead(const CharacterAppearance& appearance,
                                       const SDL2pp::Rect& dest) const {
    if (dest.w <= 0 || dest.h <= 0 || composeFrontIdle(appearance) == nullptr) {
        return;
    }
    const int headSize = characters_.sheetCellWidth(world::CreatureKind::Player);
    composer_.presentRegion(SDL2pp::Rect(0, 0, headSize, headSize), dest, Flip::None);
}

void PlayerAppearancePainter::drawBody(const CharacterAppearance& appearance,
                                       const SDL2pp::Rect& dest) const {
    if (dest.w <= 0 || dest.h <= 0) {
        return;
    }
    const world::Pose* pose = composeFrontIdle(appearance);
    if (pose == nullptr) {
        return;
    }
    const world::LayerFrame& base = pose->front();
    const int nativeW = base.cols * characters_.sheetCellWidth(world::CreatureKind::Player);
    const int nativeH = base.rows * characters_.sheetCellHeight(world::CreatureKind::Player);
    const world::PixelBox fitted = world::PixelBox{dest.x, dest.y, dest.w, dest.h}.fitCentered(
            world::PixelSize{nativeW, nativeH});
    const SDL2pp::Rect fittedDest(fitted.x, dest.y + dest.h - fitted.height, fitted.width,
                                  fitted.height);
    composer_.present(fittedDest, Flip::None);
}

const world::Pose* PlayerAppearancePainter::composeFrontIdle(
        const CharacterAppearance& appearance) const {
    const world::CreatureData* creature = characters_.find(world::CreatureKind::Player);
    if (creature == nullptr) {
        return nullptr;
    }
    const world::AppearanceResolver resolver(*creature);
    const world::EntityAppearance entityAppearance =
            resolver.appearanceFor(world::Direction::Front, world::ActionKind::Idle, 0);
    if (entityAppearance.pose == nullptr || entityAppearance.pose->empty()) {
        return nullptr;
    }
    if (!compose(world::CreatureKind::Player, world::Direction::Front, appearance,
                 *entityAppearance.pose, world::ActionKind::Idle, 0)) {
        return nullptr;
    }
    return entityAppearance.pose;
}

void PlayerAppearancePainter::presentPose(const world::CreatureKind kind, const world::Pose& pose,
                                          const SDL2pp::Rect& dest, const Flip flip) const {
    // `dest` es la celda cuadrada. CharacterLayout
    // lo ubica centrado y apoyado abajo para no deformarlo.
    const world::LayerFrame& base = pose.front();
    const world::CharacterLayout layout(world::PixelRect{dest.x, dest.y, dest.w, dest.h},
                                        characters_.drawnWidth(kind),
                                        characters_.drawnHeight(kind));
    const world::PixelRect body = layout.layerRect(base, base);

    composer_.present(SDL2pp::Rect(body.x, body.y, body.width, body.height), flip);
}

bool PlayerAppearancePainter::compose(const world::CreatureKind kind, const world::Direction facing,
                                      const CharacterAppearance& characterAppearance,
                                      const world::Pose& pose, const world::ActionKind action,
                                      const int frameIndex) const {
    if (pose.empty()) {
        return false;
    }

    const world::AppearanceData& appearance = characters_.appearanceFor(kind);
    if (!appearance.present) {
        return false;
    }

    const int cellWidth = characters_.sheetCellWidth(kind);
    const int cellHeight = characters_.sheetCellHeight(kind);
    const world::LayerFrame& base = pose.front();
    const int canvasWidth = base.cols * cellWidth;
    const int canvasHeight = base.rows * cellHeight;
    if (canvasWidth <= 0 || canvasHeight <= 0) {
        return false;
    }
    composer_.reset(canvasWidth, canvasHeight);

    const world::AppearanceSide side = sides_[static_cast<std::size_t>(facing)];
    SpriteSheet& baseSheet = sheets_.sheetOf(characters_.sheetFile(kind), cellWidth, cellHeight);

    // Coronilla y pies del frame (bordes del contenido del cuerpo): anclas
    // para lo que va sobre la cabeza y sobre las piernas. Salen del
    // contentRect de las celdas (cacheado).
    const ComposeFrame frame{
            appearance,
            characterAppearance,
            pose,
            baseSheet,
            side,
            static_cast<std::size_t>(side),
            cellHeight,
            canvasHeight,
            baseSheet.contentTop(base.frame.col, base.frame.row, base.cols, base.rows),
            baseSheet.contentBottom(base.frame.col, base.frame.row, base.cols, base.rows),
            action,
            frameIndex,
    };

    PixelRules skinRules;
    readSkinRules(appearance.skin, characterAppearance.skin, skinRules);

    // El orden de las capas es el de Stardew: cuerpo, ojos, pantalón,
    // camisa, brazos (encima de la ropa), accesorio y pelo arriba de todo.
    drawBodyLayers(frame, skinRules);
    recolorEyes(characterAppearance);
    drawPants(frame);
    const world::SheetRegion* shirtRegion =
            regionAt(optionAt(appearance.shirt.options, characterAppearance.shirt), side);
    drawShirt(frame, shirtRegion);
    drawArms(frame, skinRules, shirtRegion);
    drawAccessory(frame);
    drawHair(frame);
    return true;
}

void PlayerAppearancePainter::drawBodyLayers(const ComposeFrame& frame,
                                             const PixelRules& skinRules) const {
    // La piel se recolorea. Los brazos se dibujan después, ya con la ropa
    // puesta, para que un brazo levantado en una acción no quede tapado
    // por el parche fijo de la camisa.
    for (const world::LayerFrame& layer: frame.pose) {
        if (layer.layer != world::Layer::Body) {
            continue;
        }
        const world::SheetRegion region(layer.frame, layer.cols, layer.rows);
        composer_.drawRegion(frame.baseSheet, region, 0, 0, skinRules);
    }
}

void PlayerAppearancePainter::recolorEyes(const CharacterAppearance& characterAppearance) const {
    // Sólo las pupilas que ya trae el cuerpo, antes de que el pelo o los
    // accesorios las tapen. El primer color de la paleta es el testigo.
    if (palettes_.eyes.empty()) {
        return;
    }
    PixelRules rules;
    rules.recolors.push_back(PixelComposer::Recolor{
            paletteColor(palettes_.eyes, 0),
            paletteColor(palettes_.eyes, static_cast<int>(characterAppearance.eyes))});
    composer_.recolorCanvas(rules);
}

void PlayerAppearancePainter::drawPants(const ComposeFrame& frame) const {
    // La opción tiene tres cuadros por cara (idle + dos de caminata).
    // Caminar usa los de piernas; el resto queda en el 0.
    const world::AppearanceLayerData& pants = frame.appearance.pants;
    const world::AppearanceOption* option =
            optionAt(pants.options, frame.characterAppearance.pants);
    if (option == nullptr) {
        return;
    }
    const std::vector<world::SheetRegion>& frames = option->sides[frame.sideIndex];
    if (frames.empty()) {
        return;
    }
    int index = 0;
    if (frame.action == world::ActionKind::Walk || frame.action == world::ActionKind::Run ||
        frame.action == world::ActionKind::CarryWalk) {
        index = std::min(frame.frameIndex + 1, static_cast<int>(frames.size()) - 1);
    }
    const std::array<int, 2> at = placedAt(pants, frame.sideIndex, frame.crownY, frame.feetY);
    composer_.drawRegion(
            layerSheet(pants), frames[static_cast<std::size_t>(index)], at[0], at[1],
            tintRules(palettes_.pants, static_cast<int>(frame.characterAppearance.pantsColor)));
}

void PlayerAppearancePainter::drawShirt(const ComposeFrame& frame,
                                        const world::SheetRegion* shirtRegion) const {
    // Torso de 8x8 en su offset (las mangas se pintan en los brazos).
    if (shirtRegion == nullptr) {
        return;
    }
    drawLayer(frame, frame.appearance.shirt, *shirtRegion, PixelRules{});
}

void PlayerAppearancePainter::drawArms(const ComposeFrame& frame, const PixelRules& skinRules,
                                       const world::SheetRegion* shirtRegion) const {
    // Encima de la ropa: la piel se recolorea y las mangas testigo se
    // reemplazan por los tonos de la camisa, así el brazo va al frente con
    // su manga en vez de quedar detrás del parche fijo de la camisa.
    PixelRules armsRules = skinRules;
    if (shirtRegion != nullptr) {
        PixelRules sleeveRules;
        readSleeveRules(layerSheet(frame.appearance.shirt), *shirtRegion, sleeveRules);
        armsRules.merge(sleeveRules);
    }
    for (const world::LayerFrame& layer: frame.pose) {
        if (layer.layer != world::Layer::Arms) {
            continue;
        }
        const world::SheetRegion region(layer.frame, layer.cols, layer.rows);
        const int y = frame.canvasHeight - layer.rows * frame.cellHeight;
        composer_.drawRegion(frame.baseSheet, region, 0, y, armsRules);
    }
}

void PlayerAppearancePainter::drawAccessory(const ComposeFrame& frame) const {
    // La opción 0 no tiene caras; espalda tampoco.
    const world::SheetRegion* region = regionAt(
            optionAt(frame.appearance.accessory.options, frame.characterAppearance.accessory),
            frame.side);
    if (region != nullptr) {
        drawLayer(frame, frame.appearance.accessory, *region, PixelRules{});
    }
}

void PlayerAppearancePainter::drawHair(const ComposeFrame& frame) const {
    // Va arriba de todo y se tiñe con el color elegido.
    const world::SheetRegion* region = regionAt(
            optionAt(frame.appearance.hair.options, frame.characterAppearance.hair), frame.side);
    if (region != nullptr) {
        drawLayer(frame, frame.appearance.hair, *region,
                  tintRules(palettes_.hair, static_cast<int>(frame.characterAppearance.hairColor)));
    }
}

void PlayerAppearancePainter::drawLayer(const ComposeFrame& frame,
                                        const world::AppearanceLayerData& layer,
                                        const world::SheetRegion& region,
                                        const PixelRules& rules) const {
    const std::array<int, 2> at = placedAt(layer, frame.sideIndex, frame.crownY, frame.feetY);
    composer_.drawRegion(layerSheet(layer), region, at[0], at[1], rules);
}

PlayerAppearancePainter::Rgba PlayerAppearancePainter::paletteColor(
        const std::vector<std::array<int, 3>>& palette, const int index) const {
    const int clamped = std::clamp(index, 0, static_cast<int>(palette.size()) - 1);
    const std::array<int, 3>& rgb = palette[static_cast<std::size_t>(clamped)];
    return Rgba{static_cast<std::uint8_t>(rgb[0]), static_cast<std::uint8_t>(rgb[1]),
                static_cast<std::uint8_t>(rgb[2]), 255};
}

PlayerAppearancePainter::PixelRules PlayerAppearancePainter::tintRules(
        const std::vector<std::array<int, 3>>& palette, const int index) const {
    PixelRules rules;
    if (!palette.empty()) {
        rules.tint = true;
        rules.tintColor = paletteColor(palette, index);
    }
    return rules;
}

const world::AppearanceOption* PlayerAppearancePainter::optionAt(
        const std::vector<world::AppearanceOption>& options, const int index) const {
    if (options.empty()) {
        return nullptr;
    }
    const int clamped = std::clamp(index, 0, static_cast<int>(options.size()) - 1);
    return &options[static_cast<std::size_t>(clamped)];
}

const world::SheetRegion* PlayerAppearancePainter::regionAt(
        const world::AppearanceOption* option, const world::AppearanceSide side) const {
    if (option == nullptr) {
        return nullptr;
    }
    const std::vector<world::SheetRegion>& regions = option->sides[static_cast<std::size_t>(side)];
    if (regions.empty()) {
        return nullptr;
    }
    return &regions.front();
}

SpriteSheet& PlayerAppearancePainter::layerSheet(const world::AppearanceLayerData& layer) const {
    const std::string key = "appearance:" + layer.sheetImage;
    return sheets_.sheet(key, core::assetPath(layer.sheetImage), layer.cellWidth, layer.cellHeight);
}

std::array<int, 2> PlayerAppearancePainter::placedAt(const world::AppearanceLayerData& layer,
                                                     const std::size_t sideIndex, const int crownY,
                                                     const int feetY) const {
    const std::array<int, 2>& offset = layer.offset[sideIndex];
    const int baseY = anchorBase_.at(layer.anchor)(crownY, feetY);
    return {offset[0], offset[1] + baseY};
}

void PlayerAppearancePainter::readSkinRules(const world::SkinAppearanceData& skin, const int index,
                                            PixelRules& rules) const {
    if (skin.count <= 0 || skin.paletteSheet.empty()) {
        return;
    }
    SpriteSheet& sheet =
            sheets_.sheet("appearance:" + skin.paletteSheet, core::assetPath(skin.paletteSheet),
                          skin.cellWidth, skin.cellHeight);
    const int row = std::clamp(index, 0, skin.count - 1);
    for (int i = 0; i < render::kSkinTones; ++i) {
        rules.recolors.push_back(PixelComposer::Recolor{composer_.sample(sheet, i, 0),
                                                        composer_.sample(sheet, i, row)});
    }
}

void PlayerAppearancePainter::readSleeveRules(SpriteSheet& shirtSheet,
                                              const world::SheetRegion& region,
                                              PixelRules& rules) const {
    const int originX = region.at.col * shirtSheet.frameWidth();
    const int originY = region.at.row * shirtSheet.frameHeight();
    for (std::size_t i = 0; i < render::kSleeveMarkers.size(); ++i) {
        rules.recolors.push_back(PixelComposer::Recolor{
                Rgba{render::kSleeveMarkers[i][0], render::kSleeveMarkers[i][1],
                     render::kSleeveMarkers[i][2], 255},
                composer_.sample(shirtSheet, originX + render::kSleeveSampleX,
                                 originY + render::kSleeveSampleY[i])});
    }
}

}  // namespace sdl
