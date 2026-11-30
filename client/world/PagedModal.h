#pragma once

#include <string>

#include "world/Color.h"
#include "world/PixelBox.h"

namespace tomlcfg {
class TomlDocument;
}

namespace world {

class TomlConfigReader;

// Especificación visual base de cualquier modal centrado con pergamino cálido,
// marco de madera y paleta base ([panel], [colors]).
struct ModalShellSpec {
    ModalShellSpec();
    explicit ModalShellSpec(const tomlcfg::TomlDocument& doc);
    explicit ModalShellSpec(const TomlConfigReader& root);

    double widthFraction = 0.0;
    double heightFraction = 0.0;
    int minWidth = 0;
    int minHeight = 0;
    int maxWidth = 0;
    int maxHeight = 0;
    int framePad = 0;
    int bgInset = 0;

    Color backdropColor{};
    Color parchmentColor{};
    Color woodBorderColor{};
    Color inkColor{};
};

// Especificación visual de un modal paginado: compone ModalShellSpec con las
// flechas laterales ([arrows]) para Mapa del Mundo y Centro Comunitario.
struct PagedModalSpec {
    PagedModalSpec();
    explicit PagedModalSpec(const tomlcfg::TomlDocument& doc);

    ModalShellSpec shell;
    int arrowWidth = 0;
    int arrowHeight = 0;
    int arrowMargin = 0;
    int arrowGap = 0;
    std::string arrowLeftSheet;
    std::string arrowRightSheet;
    std::string arrowLeftFallback;
    std::string arrowRightFallback;
    int arrowFontSize = 0;
};

// Geometría base de un modal centrado: calcula el panel y el fondo interior.
class ModalShellLayout {
public:
    ModalShellLayout(int screenW, int screenH, const ModalShellSpec& spec);
    ModalShellLayout(int screenW, int screenH, const ModalShellSpec& spec,
                     const PixelSize& content);

    const PixelBox& panel() const;
    PixelBox backgroundBox() const;

private:
    void center(int screenW, int screenH, int panelW, int panelH);

    PixelBox panel_{};
    int bgInset_ = 0;
};

// Geometría pura del contenedor paginado: panel centrado, pergamino interior,
// flechas izquierda/derecha y área útil de contenido entre ambas flechas.
class PagedModalLayout: public ModalShellLayout {
public:
    PagedModalLayout(int screenW, int screenH, const PagedModalSpec& spec, int contentTopOffset,
                     int contentBottomMargin);

    const PixelBox& leftArrowRect() const;
    const PixelBox& rightArrowRect() const;
    const PixelBox& innerContentRect() const;

    bool hitsLeftArrow(int x, int y) const;
    bool hitsRightArrow(int x, int y) const;
    bool hitsAnyArrow(int x, int y) const;

private:
    PixelBox leftArrowRect_{};
    PixelBox rightArrowRect_{};
    PixelBox innerContentRect_{};
};

}  // namespace world
