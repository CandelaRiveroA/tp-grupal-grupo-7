#include "world/ToolOverlayTomlReader.h"

#include <array>
#include <vector>

#include "world/ConfigError.h"
#include "world/ToolOverlayKeys.h"

namespace world {

using tomlcfg::TomlDocument;
using Kind = ConfigErrorKind;

ToolOverlayTomlReader::ToolOverlayTomlReader(const TomlDocument& doc): doc_(doc) {}

std::map<std::string, FrameAnchor> ToolOverlayTomlReader::anchorNames() const {
    return {
            {kToolAnchorTop, FrameAnchor::Top},
            {kToolAnchorBody, FrameAnchor::Body},
            {kToolAnchorBottom, FrameAnchor::Bottom},
    };
}

OverlayLayer ToolOverlayTomlReader::readLayer(const TomlDocument& layerDoc,
                                              const std::string& layerPath) const {
    const std::size_t n = layerDoc.arraySize(layerPath);
    if (n == 2) {
        const std::array<int, 2> a = layerDoc.getIntArray<2>(layerPath);
        if (a[0] < 0 || a[1] < 0) {
            throw ConfigError(Kind::InvalidValue, layerPath);
        }
        return OverlayLayer{LayerFrame{Layer::Body, SheetCell{a[0], a[1]}, 1, 1}, 0, 0};
    }
    if (n == 4) {
        const std::array<int, 4> a = layerDoc.getIntArray<4>(layerPath);
        if (a[0] < 0 || a[1] < 0 || a[2] <= 0 || a[3] <= 0) {
            throw ConfigError(Kind::InvalidValue, layerPath);
        }
        return OverlayLayer{LayerFrame{Layer::Body, SheetCell{a[0], a[1]}, a[2], a[3]}, 0, 0};
    }
    // 6 elementos: celda + offset EN CELDAS (dx, dy) respecto del ancla
    // del frame. Es lo que permite distribuir varias celdas en 2D (el
    // chorro de la regadera). El offset puede ser negativo (arriba/izq).
    if (n == 6) {
        const std::array<int, 6> a = layerDoc.getIntArray<6>(layerPath);
        if (a[0] < 0 || a[1] < 0 || a[2] <= 0 || a[3] <= 0) {
            throw ConfigError(Kind::InvalidValue, layerPath);
        }
        return OverlayLayer{LayerFrame{Layer::Body, SheetCell{a[0], a[1]}, a[2], a[3]}, a[4], a[5]};
    }
    throw ConfigError(Kind::InvalidValue, layerPath);
}

FrameAnchor ToolOverlayTomlReader::readAnchor(const TomlDocument& frameDoc) const {
    if (!frameDoc.hasKey(kToolAnchor)) {
        return FrameAnchor::Top;
    }
    const std::string value = frameDoc.getString(kToolAnchor);
    const std::map<std::string, FrameAnchor> names = anchorNames();
    const auto it = names.find(value);
    if (it == names.end()) {
        throw ConfigError(Kind::InvalidValue, kToolAnchor);
    }
    return it->second;
}

void ToolOverlayTomlReader::readPlacement(const TomlDocument& frameDoc, OverlayFrame& frame) const {
    frame.anchor = readAnchor(frameDoc);
    if (frameDoc.hasKey(kToolOffsetX)) {
        frame.offsetX = frameDoc.getInt(kToolOffsetX);
    }
    if (frameDoc.hasKey(kToolOffsetYFrame)) {
        frame.offsetY = frameDoc.getInt(kToolOffsetYFrame);
    }
    if (frameDoc.hasKey(kToolAngle)) {
        frame.angle = frameDoc.getDouble(kToolAngle);
    }
    if (frameDoc.hasKey(kToolPivot)) {
        frame.pivotX = frameDoc.getDouble(path_.index(kToolPivot, 0));
        frame.pivotY = frameDoc.getDouble(path_.index(kToolPivot, 1));
    }
    if (frameDoc.hasKey(kToolFlip)) {
        frame.flip = frameDoc.getBool(kToolFlip);
    }
    if (frameDoc.hasKey(kToolScale)) {
        frame.scale = frameDoc.getDouble(kToolScale);
    }
    // cell_span = [cols, rows]: caja del patrón en celdas, para que todo
    // el frame entre en UNA celda lógica (el chorro no crece con el
    // grupo). Opcional; sin la clave, 0 (sin normalizar).
    if (frameDoc.hasKey(kToolCellSpan)) {
        const std::array<int, 2> span = frameDoc.getIntArray<2>(kToolCellSpan);
        if (span[0] <= 0 || span[1] <= 0) {
            throw ConfigError(Kind::InvalidValue, kToolCellSpan);
        }
        frame.cellSpanX = span[0];
        frame.cellSpanY = span[1];
    }
    // behind = true: el frame se dibuja DETRÁS del cuerpo (la pasada
    // OverlayPass::Behind). Opcional; sin la clave, false (delante).
    if (frameDoc.hasKey(kToolBehind)) {
        frame.behind = frameDoc.getBool(kToolBehind);
    }
}

ToolOverlayFrame ToolOverlayTomlReader::readFrame(const TomlDocument& frameDoc) const {
    ToolOverlayFrame frame;
    readPlacement(frameDoc, frame);

    const std::size_t layers = frameDoc.arraySize(kToolLayers);
    for (std::size_t i = 0; i < layers; ++i) {
        frame.layers.push_back(readLayer(frameDoc, path_.index(kToolLayers, i)));
    }
    return frame;
}

HeldOverlayFrame ToolOverlayTomlReader::readHeldFrame(const TomlDocument& frameDoc) const {
    HeldOverlayFrame frame;
    readPlacement(frameDoc, frame);
    if (frameDoc.hasKey(kToolDrawn)) {
        frame.drawn = frameDoc.getBool(kToolDrawn);
    }
    return frame;
}

HeldContentOverlay ToolOverlayTomlReader::readHeldContent(const std::string& base) const {
    HeldContentOverlay overlay;

    const std::string actionPath = path_.join(base, kToolAction);
    if (doc_.hasKey(actionPath)) {
        const ActionKind* kind = actionNames_.find(doc_.getString(actionPath));
        if (kind == nullptr) {
            throw ConfigError(Kind::InvalidValue, actionPath);
        }
        overlay.action = *kind;
    }

    const std::string ticksPath = path_.join(base, kToolFrameTicks);
    overlay.frameTicks = doc_.getInt(ticksPath);
    if (overlay.frameTicks <= 0) {
        throw ConfigError(Kind::InvalidValue, ticksPath);
    }

    const std::string framesPath = path_.join(base, kToolFrames);
    const std::vector<TomlDocument> frames = doc_.getTableArray(framesPath);
    if (frames.empty()) {
        throw ConfigError(Kind::InvalidValue, framesPath);
    }
    for (const TomlDocument& frameDoc: frames) {
        overlay.frames.push_back(readHeldFrame(frameDoc));
    }
    return overlay;
}

void ToolOverlayTomlReader::readAnimated(const std::string& base, AnimatedOverlay& overlay) const {
    // Acción con la que se sincroniza el overlay (opcional; sin la
    // clave, use_tool: el caso histórico de la herramienta).
    const std::string actionPath = path_.join(base, kToolAction);
    if (doc_.hasKey(actionPath)) {
        const ActionKind* kind = actionNames_.find(doc_.getString(actionPath));
        if (kind == nullptr) {
            throw ConfigError(Kind::InvalidValue, actionPath);
        }
        overlay.action = *kind;
    }

    const std::string sheetPath = path_.join(base, kToolSheet);
    overlay.sheetImage = doc_.getString(sheetPath);
    if (overlay.sheetImage.empty()) {
        throw ConfigError(Kind::InvalidValue, sheetPath);
    }

    const std::string cellPath = path_.join(base, kToolCell);
    const std::array<int, 2> cell = doc_.getIntArray<2>(cellPath);
    if (cell[0] <= 0 || cell[1] <= 0) {
        throw ConfigError(Kind::InvalidValue, cellPath);
    }
    overlay.cellWidth = cell[0];
    overlay.cellHeight = cell[1];

    const std::string ticksPath = path_.join(base, kToolFrameTicks);
    overlay.frameTicks = doc_.getInt(ticksPath);
    if (overlay.frameTicks <= 0) {
        throw ConfigError(Kind::InvalidValue, ticksPath);
    }

    // getTableArray preserva el orden de los frames (cada frame es una
    // tabla inline); recorrerlos con paths [i] los desordenaba.
    const std::string framesPath = path_.join(base, kToolFrames);
    const std::vector<TomlDocument> frames = doc_.getTableArray(framesPath);
    if (frames.empty()) {
        throw ConfigError(Kind::InvalidValue, framesPath);
    }
    for (const TomlDocument& frameDoc: frames) {
        overlay.frames.push_back(readFrame(frameDoc));
    }
}

ToolOverlayAction ToolOverlayTomlReader::readAction(const std::string& base) const {
    ToolOverlayAction action;
    readAnimated(base, action);

    // Efecto opcional que la herramienta larga durante su acción (el
    // chorro de la regadera): otra animación con su propia hoja. Es el
    // MISMO dato de animación (readAnimated), así sumar un efecto a una
    // herramienta nueva es solo datos, sin tocar el dibujo.
    const std::string effectPath = path_.join(base, kToolEffect);
    if (doc_.hasKey(effectPath)) {
        AnimatedOverlay effect;
        readAnimated(effectPath, effect);
        action.effect = effect;
    }
    return action;
}

ToolOverlayAppearance ToolOverlayTomlReader::readAppearance(const std::string& itemKey) const {
    ToolOverlayAppearance appearance;
    for (std::size_t i = 0; i < kToolDirectionKeys.size(); ++i) {
        const std::string dirBase = path_.join(itemKey, kToolDirectionKeys[i]);
        if (!doc_.hasKey(dirBase)) {
            continue;
        }
        const Direction dir = static_cast<Direction>(i);
        appearance.emplace(dir, readAction(dirBase));
    }
    return appearance;
}

ToolOverlayCatalog ToolOverlayTomlReader::read() const {
    ToolOverlayCatalog catalog;
    catalog.anchorOffsets = readAnchorOffsets();
    // Las tablas del TOML se llaman como los contentIds (el vocabulario
    // compartido): recorrerlas es recorrer el vocabulario.
    for (const auto& [kind, tableKey]: contentIds_.itemEntries()) {
        if (!doc_.hasKey(tableKey)) {
            continue;
        }
        catalog.tools.emplace(kind, readAppearance(tableKey));
    }
    // El contenido sostenido en las manos (la cosecha al recoger) es
    // UN overlay común por dirección, no uno por contenido.
    for (std::size_t i = 0; i < kToolDirectionKeys.size(); ++i) {
        const std::string dirBase = path_.join(kToolHeld, kToolDirectionKeys[i]);
        if (!doc_.hasKey(dirBase)) {
            continue;
        }
        const Direction dir = static_cast<Direction>(i);
        catalog.heldContent.emplace(dir, readHeldContent(dirBase));
    }
    return catalog;
}

std::map<FrameAnchor, int> ToolOverlayTomlReader::readAnchorOffsets() const {
    std::map<FrameAnchor, int> offsets;
    if (!doc_.hasKey(kToolOffset)) {
        return offsets;
    }
    // La tabla [offset] mapea nombre de anclaje -> px. Reusa el mismo
    // vocabulario de anclajes que los frames (anchorNames).
    for (const auto& [name, anchor]: anchorNames()) {
        const std::string path = path_.join(kToolOffset, name);
        if (doc_.hasKey(path)) {
            offsets.emplace(anchor, doc_.getInt(path));
        }
    }
    return offsets;
}

}  // namespace world
