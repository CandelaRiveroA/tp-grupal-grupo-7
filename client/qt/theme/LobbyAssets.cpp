#include "LobbyAssets.h"

#include <QColor>
#include <QImage>
#include <QMargins>
#include <QPainter>
#include <QRect>
#include <QtGlobal>
#include <map>

#include "qt/theme/CharacterRects.h"
#include "qt/theme/PromptRects.h"
#include "qt/theme/SaveListRects.h"
#include "qt/theme/WorldSpriteRects.h"
#include "qt_theme/NineSlice.h"

static_assert(static_cast<int>(LobbyAssets::TitleSprite::Exit) < ATLAS_BUTTON_COUNT,
              "TitleSprite tiene más botones que el atlas");

LobbyAssets::LobbyAssets() {
    buildTitle();
    buildPrompt();
    buildCharacter();
    buildSaveList();
    buildWorld();
}

const LobbyAssets::TitleAssets& LobbyAssets::title() const { return title_; }

const QPixmap& LobbyAssets::titleButton(TitleSprite sprite) const {
    return title_.buttons[static_cast<int>(sprite)];
}

const QPixmap& LobbyAssets::titleButtonHover(TitleSprite sprite) const {
    return title_.buttonsHover[static_cast<int>(sprite)];
}

const LobbyAssets::PromptAssets& LobbyAssets::prompt() const { return prompt_; }

const LobbyAssets::CharacterAssets& LobbyAssets::character() const { return character_; }

const LobbyAssets::SaveListAssets& LobbyAssets::saveList() const { return saveList_; }

QPixmap LobbyAssets::worldPanelFrame(int width, int height) const {
    if (worldFrameBlock_.isNull()) {
        return QPixmap();
    }
    return uniformNineSlice(worldFrameBlock_, WorldSpriteRects::kFrameSlice, width, height,
                            WorldSpriteRects::kFrameScale);
}

const QPixmap& LobbyAssets::worldSelectedBorder() const { return worldSelectedBorder_; }

const QPixmap& LobbyAssets::worldIconFor(std::uint32_t worldId) const {
    return worldIconFrom(worldIcons_, worldId);
}

const QPixmap& LobbyAssets::worldHoverIconFor(std::uint32_t worldId) const {
    return worldIconFrom(worldHoverIcons_, worldId);
}

void LobbyAssets::buildTitle() {
    const QPixmap plate = loadPixmap(":/ui/title/username_plate.png");
    if (!plate.isNull()) {
        title_.nameplate = scaledNearest(plate, TITLE_PLATE_W, TITLE_PLATE_H);
    }

    const QPixmap atlas = loadPixmap(":/ui/title/atlas.png");
    if (atlas.isNull()) {
        return;
    }

    title_.logo =
            scaledTimesTwo(atlas.copy(ATLAS_LOGO_X, ATLAS_LOGO_Y, ATLAS_LOGO_W, ATLAS_LOGO_H));

    for (int i = 0; i < ATLAS_BUTTON_COUNT; ++i) {
        const int x = ATLAS_BUTTON_W * i;
        title_.buttons[i] = scaledTimesTwo(
                atlas.copy(x, ATLAS_BUTTON_NORMAL_Y, ATLAS_BUTTON_W, ATLAS_BUTTON_H));
        title_.buttonsHover[i] =
                scaledTimesTwo(atlas.copy(x, ATLAS_BUTTON_HOVER_Y, ATLAS_BUTTON_W, ATLAS_BUTTON_H));
    }

    title_.back = scaledTimesTwo(
            atlas.copy(ATLAS_BACK_X, ATLAS_BACK_Y_NORMAL, ATLAS_BACK_W, ATLAS_BACK_H));
    title_.backHover = scaledTimesTwo(
            atlas.copy(ATLAS_BACK_X, ATLAS_BACK_Y_HOVER, ATLAS_BACK_W, ATLAS_BACK_H));
}

// Las rutas se cargan en cada build*: QPixmap cachea los recursos del qrc.
void LobbyAssets::buildPrompt() {
    prompt_.scrollBanner = assembleScroll(loadPixmap(":/ui/join/scroll.png"));
    prompt_.inputBox = uniformNineSlice(loadPixmap(":/ui/join/input_box.png"),
                                        PromptRects::kInputSlice, PromptRects::kInputLogicalW,
                                        PromptRects::kInputLogicalH, PromptRects::kInputScale);
    prompt_.okButton = scaledNearest(loadPixmap(":/ui/join/ok.png"), PromptRects::kOkSize,
                                     PromptRects::kOkSize);
    prompt_.okButtonHover = brightenPercent(prompt_.okButton, PromptRects::kHoverBright);
}

void LobbyAssets::buildCharacter() {
    character_.windowBox =
            uniformNineSlice(loadPixmap(":/ui/join/input_box.png"), CharacterRects::kWindowSlice,
                             CharacterRects::kWindowLogicalW, CharacterRects::kWindowLogicalH,
                             CharacterRects::kWindowScale);
    character_.okButton = scaledNearest(loadPixmap(":/ui/join/ok.png"), CharacterRects::kOkSize,
                                        CharacterRects::kOkSize);
    character_.okButtonHover = brightenPercent(character_.okButton, CharacterRects::kHoverBright);

    // La hoja trae dos fondos lado a lado (diurno | nocturno); se usa el diurno.
    character_.portraitBackground =
            loadPixmap(":/ui/character/backgrounds.png")
                    .copy(0, 0, CharacterRects::kPreviewW, CharacterRects::kPreviewH);
    character_.leftArrow = scaledNearest(loadPixmap(":/ui/character/arrow_left.png"),
                                         CharacterRects::kArrowW, CharacterRects::kArrowH);
    character_.leftArrowHover = brightenPercent(character_.leftArrow, CharacterRects::kHoverBright);
    character_.rightArrow = scaledNearest(loadPixmap(":/ui/character/arrow_right.png"),
                                          CharacterRects::kArrowW, CharacterRects::kArrowH);
    character_.rightArrowHover =
            brightenPercent(character_.rightArrow, CharacterRects::kHoverBright);
    character_.inputBox = characterInputBoxFrom(loadPixmap(":/ui/character/text_box.png"));
}

void LobbyAssets::buildSaveList() {
    saveList_.windowBox =
            uniformNineSlice(loadPixmap(":/ui/join/input_box.png"), SaveListRects::kWindowSlice,
                             SaveListRects::kWindowLogicalW, SaveListRects::kWindowLogicalH,
                             SaveListRects::kWindowScale);
    saveList_.rowBox = uniformNineSlice(loadPixmap(":/ui/character/recessed_box.png"),
                                        SaveListRects::kRowSlice, SaveListRects::kRowLogicalW,
                                        SaveListRects::kRowLogicalH, SaveListRects::kRowScale);
    saveList_.rowBoxHover = tintSaveRowHover(saveList_.rowBox);
    saveList_.upArrow = scaledNearest(loadPixmap(":/ui/save/arrow_up.png"),
                                      SaveListRects::kScrollArrowW, SaveListRects::kScrollArrowH);
    saveList_.upArrowHover = brightenPercent(saveList_.upArrow, SaveListRects::kHoverBright);
    saveList_.downArrow = scaledNearest(loadPixmap(":/ui/save/arrow_down.png"),
                                        SaveListRects::kScrollArrowW, SaveListRects::kScrollArrowH);
    saveList_.downArrowHover = brightenPercent(saveList_.downArrow, SaveListRects::kHoverBright);
    saveList_.deleteIcon = scaledNearest(loadPixmap(":/ui/save/delete.png"),
                                         SaveListRects::kDeleteSize, SaveListRects::kDeleteSize);
    saveList_.deleteIconHover = brightenPercent(saveList_.deleteIcon, SaveListRects::kHoverBright);
    saveList_.coinIcon = scaledNearest(loadPixmap(":/ui/save/coin.png"), SaveListRects::kCoinW,
                                       SaveListRects::kCoinH);
    saveList_.clockIcon = scaledNearest(loadPixmap(":/ui/save/clock.png"), SaveListRects::kClockW,
                                        SaveListRects::kClockH);
    saveList_.coopBadge = scaledNearest(loadPixmap(":/ui/save/coop_badge.png"),
                                        SaveListRects::kCoopBadgeW, SaveListRects::kCoopBadgeH);
}

void LobbyAssets::buildWorld() {
    const QPixmap menuTiles = loadPixmap(WorldSpriteRects::kMenuTilesPath);
    const QPixmap iconSheet = loadPixmap(WorldSpriteRects::kWorldIconsPath);
    if (!menuTiles.isNull()) {
        worldFrameBlock_ = menuTiles.copy(
                QRect(WorldSpriteRects::kFrameNormalSourceX, WorldSpriteRects::kFrameNormalSourceY,
                      WorldSpriteRects::kFrameVisibleSize, WorldSpriteRects::kFrameVisibleSize));
        worldSelectedBorder_ =
                uniformNineSlice(menuTiles.copy(QRect(WorldSpriteRects::kFrameSelectedSourceX,
                                                      WorldSpriteRects::kFrameSelectedSourceY,
                                                      WorldSpriteRects::kFrameSourceSize,
                                                      WorldSpriteRects::kFrameSourceSize)),
                                 WorldSpriteRects::kFrameSlice, WorldSpriteRects::kIconWidth,
                                 WorldSpriteRects::kIconHeight, WorldSpriteRects::kFrameScale);
    }

    for (int index = 0; index < WorldSpriteRects::kIconCount; ++index) {
        const QPixmap cell = iconSheet.copy(QRect(index * WorldSpriteRects::kIconNativeWidth, 0,
                                                  WorldSpriteRects::kIconNativeWidth,
                                                  WorldSpriteRects::kIconNativeHeight));
        const QPixmap icon =
                scaledNearest(cell, WorldSpriteRects::kIconWidth, WorldSpriteRects::kIconHeight);
        const auto id = static_cast<std::uint32_t>(WorldSpriteRects::kFirstWorldId + index);
        worldIcons_.emplace(id, icon);
        worldHoverIcons_.emplace(id, brightenPercent(icon, WorldSpriteRects::kHoverBright));
    }
}

QPixmap LobbyAssets::loadPixmap(const char* path) {
    QPixmap sprite(path);
    if (sprite.isNull()) {
        qWarning("LobbyAssets: %s no carga (alias mal escrito en el .qrc o archivo ausente).",
                 path);
    }
    return sprite;
}

QPixmap LobbyAssets::scaledNearest(const QPixmap& sprite, int width, int height) {
    return sprite.scaled(width, height, Qt::IgnoreAspectRatio, Qt::FastTransformation);
}

QPixmap LobbyAssets::scaledTimesTwo(const QPixmap& sprite) {
    return scaledNearest(sprite, sprite.width() * 2, sprite.height() * 2);
}

QPixmap LobbyAssets::brightenPercent(const QPixmap& sprite, int percent) {
    QImage image = sprite.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(row[x]) == 0) {
                continue;
            }
            row[x] = QColor::fromRgba(row[x]).lighter(percent).rgba();
        }
    }
    return QPixmap::fromImage(image);
}

// Tres piezas: los rollos de los extremos se copian intactos y solo la
// columna central de 1 px se estira, para no deformar los bordes del cartel.
QPixmap LobbyAssets::assembleScroll(const QPixmap& scroll) {
    const int leftW = PromptRects::kScrollPieceW;
    const int rightW = PromptRects::kScrollPieceW;
    const int midW = PromptRects::kScrollLogicalW - leftW - rightW;

    QPixmap banner(PromptRects::kScrollLogicalW, PromptRects::kScrollPieceH);
    banner.fill(Qt::transparent);
    QPainter painter(&banner);
    painter.drawPixmap(0, 0, scroll.copy(0, 0, leftW, PromptRects::kScrollPieceH));
    painter.drawPixmap(
            leftW, 0,
            scaledNearest(scroll.copy(PromptRects::kScrollMidX, 0, 1, PromptRects::kScrollPieceH),
                          midW, PromptRects::kScrollPieceH));
    painter.drawPixmap(
            leftW + midW, 0,
            scroll.copy(PromptRects::kScrollRightX, 0, rightW, PromptRects::kScrollPieceH));
    painter.end();

    return scaledTimesTwo(banner);
}

QPixmap LobbyAssets::characterInputBoxFrom(const QPixmap& source) {
    const QPixmap logical = scaledNearest(source, source.width() / CharacterRects::kInputSourceDiv,
                                          source.height() / CharacterRects::kInputSourceDiv);
    const QMargins margins(CharacterRects::kInputMarginLeft, CharacterRects::kInputMarginTop,
                           CharacterRects::kInputMarginRight, CharacterRects::kInputMarginBottom);
    return NineSlice(logical, margins)
            .build(CharacterRects::kInputLogicalW, CharacterRects::kInputLogicalH,
                   CharacterRects::kInputScale);
}

QPixmap LobbyAssets::tintSaveRowHover(const QPixmap& row) {
    QImage image = row.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = line[x];
            if (qAlpha(pixel) == 0) {
                continue;
            }
            const int r = qRed(pixel);
            const int g = qGreen(pixel);
            const int b = qBlue(pixel);
            const int average = (r + g + b) / 3;
            if (average < SaveListRects::kHoverKeepMax) {
                continue;
            }
            line[x] = qRgba(r * SaveListRects::kHoverTintR / 100,
                            g * SaveListRects::kHoverTintG / 100,
                            b * SaveListRects::kHoverTintB / 100, qAlpha(pixel));
        }
    }
    return QPixmap::fromImage(image);
}

const QPixmap& LobbyAssets::worldIconFrom(const std::map<std::uint32_t, QPixmap>& icons,
                                          std::uint32_t worldId) {
    const auto icon = icons.find(worldId);
    if (icon != icons.end()) {
        return icon->second;
    }
    return icons.at(WorldSpriteRects::kDefaultWorldId);
}

QPixmap LobbyAssets::uniformNineSlice(const QPixmap& source, int slice, int width, int height,
                                      int scale) {
    return NineSlice(source, QMargins(slice, slice, slice, slice)).build(width, height, scale);
}
