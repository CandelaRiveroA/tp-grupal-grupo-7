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
    struct TitleAssets {
        QPixmap logo;
        QPixmap nameplate;
        std::array<QPixmap, ATLAS_BUTTON_COUNT> buttons;
        std::array<QPixmap, ATLAS_BUTTON_COUNT> buttonsHover;
        QPixmap back;
        QPixmap backHover;
    };

    struct JoinCodeAssets {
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
    const QPixmap& titleButton(int index) const;
    const QPixmap& titleButtonHover(int index) const;

    const JoinCodeAssets& joinCode() const;
    const CharacterAssets& character() const;
    const SaveListAssets& saveList() const;

    QPixmap worldPanelFrame(int width, int height) const;
    const QPixmap& worldSelectedBorder() const;
    const QPixmap& worldIconFor(std::uint32_t worldId) const;
    const QPixmap& worldHoverIconFor(std::uint32_t worldId) const;

private:
    QPixmap nullPixmap_;
    TitleAssets title_;
    JoinCodeAssets joinCode_;
    CharacterAssets character_;
    SaveListAssets saveList_;

    QPixmap worldFrameBlock_;
    QPixmap worldSelectedBorder_;
    std::map<std::uint32_t, QPixmap> worldIcons_;
    std::map<std::uint32_t, QPixmap> worldHoverIcons_;

    void buildTitle();
    void buildSharedAndForms(const QPixmap& inputBoxSource, const QPixmap& okSource);
    void buildWorld();

    static QPixmap loadPixmap(const char* path);
    static QPixmap scaledNearest(const QPixmap& sprite, int width, int height);
    static QPixmap scaledTimesTwo(const QPixmap& sprite);
    static QPixmap brightenPercent(const QPixmap& sprite, int percent);
    static QPixmap assembleScroll(const QPixmap& scroll);
    static QPixmap characterInputBoxFrom(const QPixmap& source);
    static QPixmap tintSaveRowHover(const QPixmap& row);
    static const QPixmap& worldIconFrom(const std::map<std::uint32_t, QPixmap>& icons,
                                        std::uint32_t worldId);
};
