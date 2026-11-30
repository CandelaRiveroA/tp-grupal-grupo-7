#include "CharacterSpriteComposer.h"

#include <QPainter>
#include <algorithm>
#include <array>
#include <map>
#include <vector>

#include "qt/theme/CharacterSheetRects.h"
#include "qt/theme/CharacterSheets.h"
#include "qt/theme/SkinRecolorer.h"
#include "world/CharacterCatalog.h"
#include "world/CharacterPalettes.h"
#include "world/ConfigError.h"
#include "world/CreatureCatalog.h"
#include "world/ViewDirection.h"

struct CharacterSpriteComposer::BuildContext {
    CharacterSheets sheets;
    SkinRecolorer skins;
    QRect bodyRect;
    QRect armsRect;
    std::vector<SleevePixel> sleeve;

    BuildContext(): sheets(), skins(sheets.skins()), bodyRect(), armsRect(), sleeve() {}
};

CharacterSpriteComposer::CharacterSpriteComposer(const world::CharacterCatalog& characters,
                                                 const world::CharacterPalettes& palettes,
                                                 QObject* parent):
        CharacterLayerSource(parent),
        layers_(),
        tintColors_(),
        tints_({{CharacterLayer::Hair, CharacterLayer::HairColor},
                {CharacterLayer::Pants, CharacterLayer::PantsColor}}) {
    build(characters, palettes);
}

QSize CharacterSpriteComposer::canvasSize() const {
    return QSize(CharacterSheetRects::kCanvasW, CharacterSheetRects::kCanvasH);
}

std::uint8_t CharacterSpriteComposer::count(CharacterLayer layer) const {
    const auto pixmaps = layers_.find(layer);
    if (pixmaps != layers_.end()) {
        return static_cast<std::uint8_t>(pixmaps->second.size());
    }
    const auto tints = tintColors_.find(layer);
    if (tints != tintColors_.end()) {
        return static_cast<std::uint8_t>(tints->second.size());
    }
    return 0;
}

QPixmap CharacterSpriteComposer::layerPixmap(CharacterLayer layer,
                                             const CharacterAppearance& appearance) const {
    const auto found = layers_.find(layer);
    const std::uint8_t index = fields_.value(appearance, layer);
    if (found == layers_.end() || index >= found->second.size()) {
        return QPixmap();
    }
    const QPixmap& sprite = found->second[index];
    const auto tint = tints_.find(layer);
    if (tint == tints_.end()) {
        return sprite;
    }
    return tinted(sprite, tintColor(tint->second, fields_.value(appearance, tint->second)));
}

QColor CharacterSpriteComposer::tintColor(CharacterLayer layer, std::uint8_t index) const {
    const auto found = tintColors_.find(layer);
    if (found == tintColors_.end() || index >= found->second.size()) {
        return QColor();
    }
    return found->second[index];
}

// Multiplica cada pixel por el tinte: conserva el sombreado y el alfa.
QPixmap CharacterSpriteComposer::tinted(const QPixmap& sprite, const QColor& color) const {
    if (sprite.isNull() || !color.isValid()) {
        return sprite;
    }

    QImage image = sprite.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = row[x];
            const int alpha = qAlpha(pixel);
            if (alpha == 0) {
                continue;
            }
            row[x] = qRgba(qRed(pixel) * color.red() / 255, qGreen(pixel) * color.green() / 255,
                           qBlue(pixel) * color.blue() / 255, alpha);
        }
    }
    return QPixmap::fromImage(image);
}

void CharacterSpriteComposer::build(const world::CharacterCatalog& characters,
                                    const world::CharacterPalettes& palettes) {
    BuildContext context;
    readPose(characters, context);
    readSleeve(context);

    buildSkin(context);
    buildPants(context);
    buildPantsColor(palettes);
    buildShirt(context);
    buildEyes(context, palettes);
    buildAccessory(context);
    buildHairColor(palettes);
    buildHair(context);
}

// Cuerpo y brazos del cuadro frente / idle, tal como los dibuja SDL.
void CharacterSpriteComposer::readPose(const world::CharacterCatalog& characters,
                                       BuildContext& context) const {
    const world::CreatureKind kind = world::CreatureKind::Player;
    const int cellW = characters.sheetCellWidth(kind);
    const int cellH = characters.sheetCellHeight(kind);
    const world::DirectionAppearance& front =
            characters.dataFor(kind).directions[static_cast<int>(world::Direction::Front)];
    const auto idleIt = front.actions.find(world::ActionKind::Idle);
    if (idleIt == front.actions.end() || idleIt->second.frames.empty()) {
        throw world::ConfigError(world::ConfigErrorKind::MissingStructure,
                                 "characters.player.front.idle");
    }

    const std::map<world::Layer, QRect*> targets = {
            {world::Layer::Body, &context.bodyRect},
            {world::Layer::Arms, &context.armsRect},
    };
    for (const world::LayerFrame& layer: idleIt->second.frames.front()) {
        const auto target = targets.find(layer.layer);
        if (target != targets.end()) {
            *target->second = QRect(layer.frame.col * cellW, layer.frame.row * cellH,
                                    layer.cols * cellW, layer.rows * cellH);
        }
    }
    if (context.bodyRect.isEmpty()) {
        throw world::ConfigError(world::ConfigErrorKind::MissingStructure,
                                 "characters.player.front.idle");
    }
}

// Los brazos se anclan abajo del cuerpo, igual que en SDL.
QPoint CharacterSpriteComposer::armsOrigin(const BuildContext& context) const {
    return QPoint(
            CharacterSheetRects::kBodyX,
            CharacterSheetRects::kBodyY + context.bodyRect.height() - context.armsRect.height());
}

void CharacterSpriteComposer::readSleeve(BuildContext& context) const {
    if (context.armsRect.isEmpty()) {
        return;
    }
    const std::map<QRgb, int> tones = {
            {CharacterSheetRects::kSleeveDarkRgb, 0},
            {CharacterSheetRects::kSleeveMidRgb, 1},
            {CharacterSheetRects::kSleeveLightRgb, 2},
    };
    const QImage arms =
            context.sheets.base().copy(context.armsRect).convertToFormat(QImage::Format_ARGB32);
    const QPoint origin = armsOrigin(context);
    for (int y = 0; y < arms.height(); ++y) {
        const auto* row = reinterpret_cast<const QRgb*>(arms.constScanLine(y));
        for (int x = 0; x < arms.width(); ++x) {
            const QRgb pixel = row[x];
            const auto tone = tones.find(pixel & CharacterSheetRects::kRgbMask);
            if (qAlpha(pixel) == 255 && tone != tones.end()) {
                context.sleeve.push_back({origin + QPoint(x, y), tone->second});
            }
        }
    }
}

QImage CharacterSpriteComposer::blankCanvas() const {
    QImage canvas(CharacterSheetRects::kCanvasW, CharacterSheetRects::kCanvasH,
                  QImage::Format_ARGB32);
    canvas.fill(Qt::transparent);
    return canvas;
}

QPixmap CharacterSpriteComposer::placed(const QImage& piece, const QPoint& at) const {
    QImage canvas = blankCanvas();
    QPainter painter(&canvas);
    painter.drawImage(at, piece);
    painter.end();
    return QPixmap::fromImage(canvas);
}

void CharacterSpriteComposer::buildSkin(const BuildContext& context) {
    QImage canvas = blankCanvas();
    QPainter painter(&canvas);
    painter.drawImage(QPoint(CharacterSheetRects::kBodyX, CharacterSheetRects::kBodyY),
                      context.sheets.base().copy(context.bodyRect));
    if (!context.armsRect.isEmpty()) {
        painter.drawImage(armsOrigin(context), context.sheets.base().copy(context.armsRect));
    }
    painter.end();

    for (int row = 0; row < context.skins.count(); ++row) {
        layers_[CharacterLayer::Skin].push_back(
                QPixmap::fromImage(context.skins.recolor(canvas, row)));
    }
}

// Se puede teñir si casi todos sus pixeles son grises.
bool CharacterSpriteComposer::isDyeable(const QImage& cell) const {
    const QImage argb = cell.convertToFormat(QImage::Format_ARGB32);
    int opaque = 0;
    int grey = 0;
    for (int y = 0; y < argb.height(); ++y) {
        const auto* row = reinterpret_cast<const QRgb*>(argb.constScanLine(y));
        for (int x = 0; x < argb.width(); ++x) {
            const QRgb pixel = row[x];
            if (qAlpha(pixel) == 0) {
                continue;
            }
            ++opaque;
            const int spread = std::max({qRed(pixel), qGreen(pixel), qBlue(pixel)}) -
                               std::min({qRed(pixel), qGreen(pixel), qBlue(pixel)});
            grey += spread < CharacterSheetRects::kPantsGreySpread ? 1 : 0;
        }
    }
    return opaque > 0 && grey * 100 >= opaque * CharacterSheetRects::kPantsDyeablePercent;
}

void CharacterSpriteComposer::buildPants(const BuildContext& context) {
    for (int i = 0; i < CharacterSheetRects::kPantsCells; ++i) {
        const QRect cell(i * CharacterSheetRects::kPantsStrideX, 0, CharacterSheetRects::kPantsW,
                         CharacterSheetRects::kPantsH);
        const QImage image = context.sheets.pants().copy(cell);
        if (!isDyeable(image)) {
            continue;
        }
        layers_[CharacterLayer::Pants].push_back(
                placed(image, QPoint(CharacterSheetRects::kBodyX, CharacterSheetRects::kBodyY)));
    }
}

void CharacterSpriteComposer::buildPantsColor(const world::CharacterPalettes& palettes) {
    for (const std::array<int, 3>& rgb: palettes.pants) {
        tintColors_[CharacterLayer::PantsColor].push_back(QColor(rgb[0], rgb[1], rgb[2]));
    }
}

// Torso de 8x8 mas las mangas, con tres tonos tomados de la camisa.
void CharacterSpriteComposer::buildShirt(const BuildContext& context) {
    for (int i = 0; i < CharacterSheetRects::kShirtCount; ++i) {
        const int originX =
                (i % CharacterSheetRects::kShirtColumns) * CharacterSheetRects::kShirtSize;
        const int originY =
                (i / CharacterSheetRects::kShirtColumns) * CharacterSheetRects::kShirtStrideY;
        const QRect cell(originX, originY, CharacterSheetRects::kShirtSize,
                         CharacterSheetRects::kShirtSize);

        QImage canvas = blankCanvas();
        QPainter painter(&canvas);
        painter.drawImage(QPoint(CharacterSheetRects::kBodyX + CharacterSheetRects::kShirtX,
                                 CharacterSheetRects::kBodyY + CharacterSheetRects::kShirtY),
                          context.sheets.shirts().copy(cell));
        painter.end();

        const QRgb tones[] = {
                context.sheets.shirts().pixel(originX + CharacterSheetRects::kSleeveSampleX,
                                              originY + CharacterSheetRects::kSleeveDarkY),
                context.sheets.shirts().pixel(originX + CharacterSheetRects::kSleeveSampleX,
                                              originY + CharacterSheetRects::kSleeveMidY),
                context.sheets.shirts().pixel(originX + CharacterSheetRects::kSleeveSampleX,
                                              originY + CharacterSheetRects::kSleeveLightY),
        };
        for (const SleevePixel& pixel: context.sleeve) {
            if (qAlpha(tones[pixel.tone]) == 255) {
                canvas.setPixel(pixel.at, tones[pixel.tone]);
            }
        }
        layers_[CharacterLayer::Shirt].push_back(QPixmap::fromImage(canvas));
    }
}

// Solo repinta las pupilas que ya trae el cuerpo.
void CharacterSpriteComposer::buildEyes(const BuildContext& context,
                                        const world::CharacterPalettes& palettes) {
    const QImage body =
            context.sheets.base().copy(context.bodyRect).convertToFormat(QImage::Format_ARGB32);
    for (const std::array<int, 3>& rgb: palettes.eyes) {
        const QRgb eyeRgb = qRgba(rgb[0], rgb[1], rgb[2], 255);
        QImage eyes(body.size(), QImage::Format_ARGB32);
        eyes.fill(Qt::transparent);
        for (int y = 0; y < body.height(); ++y) {
            const auto* src = reinterpret_cast<const QRgb*>(body.constScanLine(y));
            auto* dst = reinterpret_cast<QRgb*>(eyes.scanLine(y));
            for (int x = 0; x < body.width(); ++x) {
                const QRgb pixel = src[x];
                if (qAlpha(pixel) == 255 &&
                    (pixel & CharacterSheetRects::kRgbMask) == CharacterSheetRects::kPupilRgb) {
                    dst[x] = eyeRgb;
                }
            }
        }
        layers_[CharacterLayer::Eyes].push_back(
                placed(eyes, QPoint(CharacterSheetRects::kBodyX, CharacterSheetRects::kBodyY)));
    }
}

void CharacterSpriteComposer::buildAccessory(const BuildContext& context) {
    layers_[CharacterLayer::Accessory].push_back(QPixmap::fromImage(blankCanvas()));
    for (int k = 0; k < CharacterSheetRects::kAccCount - 1; ++k) {
        const QRect cell((k % CharacterSheetRects::kAccColumns) * CharacterSheetRects::kAccSize,
                         (k / CharacterSheetRects::kAccColumns) * CharacterSheetRects::kAccStrideY,
                         CharacterSheetRects::kAccSize, CharacterSheetRects::kAccSize);
        layers_[CharacterLayer::Accessory].push_back(
                placed(context.sheets.accessories().copy(cell),
                       QPoint(CharacterSheetRects::kBodyX,
                              CharacterSheetRects::kBodyY + CharacterSheetRects::kAccOffsetY)));
    }
}

void CharacterSpriteComposer::buildHairColor(const world::CharacterPalettes& palettes) {
    for (const std::array<int, 3>& rgb: palettes.hair) {
        tintColors_[CharacterLayer::HairColor].push_back(QColor(rgb[0], rgb[1], rgb[2]));
    }
}

void CharacterSpriteComposer::buildHair(const BuildContext& context) {
    for (int i = 0; i < CharacterSheetRects::kHairCount; ++i) {
        const QRect cell(
                (i % CharacterSheetRects::kHairColumns) * CharacterSheetRects::kHairW,
                (i / CharacterSheetRects::kHairColumns) * CharacterSheetRects::kHairStrideY,
                CharacterSheetRects::kHairW, CharacterSheetRects::kHairH);
        layers_[CharacterLayer::Hair].push_back(
                placed(context.sheets.hairstyles().copy(cell),
                       QPoint(CharacterSheetRects::kBodyX,
                              CharacterSheetRects::kBodyY + CharacterSheetRects::kHairOffsetY)));
    }
}
