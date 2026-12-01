#pragma once

#include <QPixmap>
#include <array>
#include <cstdint>
#include <map>

#include "qt_theme/TitleSpriteRects.h"

// Carga y escala una sola vez todos los sprites del lobby para evitar
// recargas y reprocesamientos duplicados entre pantallas y widgets.
class LobbyAssets {
public:
    // Botones del atlas del título, en su orden de izquierda a derecha.
    enum class TitleSprite { NewGame, Load, Coop, Exit };

    struct TitleAssets {
        QPixmap logo;
        QPixmap nameplate;
        std::array<QPixmap, ATLAS_BUTTON_COUNT> buttons;
        std::array<QPixmap, ATLAS_BUTTON_COUNT> buttonsHover;
        QPixmap back;
        QPixmap backHover;
    };

    struct PromptAssets {
        QPixmap scrollBanner;
        QPixmap inputBox;
        QPixmap okButton;
        QPixmap okButtonHover;
    };

    struct CharacterAssets {
        QPixmap portraitBackground;
        QPixmap leftArrow;
        QPixmap leftArrowHover;
        QPixmap rightArrow;
        QPixmap rightArrowHover;
        QPixmap okButton;
        QPixmap okButtonHover;
        QPixmap inputBox;
        QPixmap windowBox;
    };

    struct SaveListAssets {
        QPixmap windowBox;
        QPixmap rowBox;
        QPixmap rowBoxHover;
        QPixmap upArrow;
        QPixmap upArrowHover;
        QPixmap downArrow;
        QPixmap downArrowHover;
        QPixmap deleteIcon;
        QPixmap deleteIconHover;
        QPixmap coinIcon;
        QPixmap clockIcon;
        QPixmap coopBadge;
    };

    LobbyAssets();

    const TitleAssets& title() const;
    const QPixmap& titleButton(TitleSprite sprite) const;
    const QPixmap& titleButtonHover(TitleSprite sprite) const;

    const PromptAssets& prompt() const;
    const CharacterAssets& character() const;
    const SaveListAssets& saveList() const;

    QPixmap worldPanelFrame(int width, int height) const;
    const QPixmap& worldSelectedBorder() const;
    const QPixmap& worldIconFor(std::uint32_t worldId) const;
    const QPixmap& worldHoverIconFor(std::uint32_t worldId) const;

private:
    TitleAssets title_;
    PromptAssets prompt_;
    CharacterAssets character_;
    SaveListAssets saveList_;

    QPixmap worldFrameBlock_;
    QPixmap worldSelectedBorder_;
    std::map<std::uint32_t, QPixmap> worldIcons_;
    std::map<std::uint32_t, QPixmap> worldHoverIcons_;

    void buildTitle();
    void buildPrompt();
    void buildCharacter();
    void buildSaveList();
    void buildWorld();

    static QPixmap loadPixmap(const char* path);
    static QPixmap scaledNearest(const QPixmap& sprite, int width, int height);
    static QPixmap scaledTimesTwo(const QPixmap& sprite);
    // 9-slice con el mismo borde de cada lado.
    static QPixmap uniformNineSlice(const QPixmap& source, int slice, int width, int height,
                                    int scale);
    static QPixmap brightenPercent(const QPixmap& sprite, int percent);
    static QPixmap assembleScroll(const QPixmap& scroll);
    static QPixmap characterInputBoxFrom(const QPixmap& source);
    static QPixmap tintSaveRowHover(const QPixmap& row);
    static const QPixmap& worldIconFrom(const std::map<std::uint32_t, QPixmap>& icons,
                                        std::uint32_t worldId);
};
