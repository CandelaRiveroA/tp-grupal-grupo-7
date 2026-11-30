#pragma once

#include <QColor>
#include <QList>
#include <QMargins>
#include <QSize>
#include <QString>
#include <map>
#include <string>
#include <vector>

#include "toml/TomlDocument.h"
#include "world_model/FieldReader.h"
#include "world_model/PlacementRejection.h"
#include "world_model/WorldVocabulary.h"

#include "DocumentOperation.h"
#include "EditorTool.h"
#include "EditorUiConfig.h"

// Traduce y valida editor_ui.toml a EditorUiConfig; lanza worldmodel::FormatError(kind, path).
class EditorUiConfigReader {
public:
    explicit EditorUiConfigReader(const tomlcfg::TomlDocument& doc);

    // Abre el recurso Qt y lo traduce; UnreadableInput si no se puede abrir.
    static EditorUiConfig fromResource(const QString& resourcePath);

    EditorUiConfig read() const;

private:
    EditorUiConfig::OverlayColors readColors() const;
    void readMarkers(EditorUiConfig::Data& data) const;
    std::vector<EditorUiConfig::PortalEntry> readPortals() const;
    std::vector<EditorUiConfig::PortalSizeOption> readPortalSizes() const;
    std::map<worldmodel::RejectionKind, EditorUiConfig::RejectionMessage> readRejections() const;
    std::map<UiText, QString> readTexts() const;
    std::map<DocumentOperation, QString> readOperationErrors() const;

    EditorUiLayout readLayout() const;
    EditorUiLayout::Workspace readWorkspace() const;
    std::vector<ToolButtonSpec> readTools() const;
    EditorUiLayout::Canvas readCanvas() const;
    EditorUiLayout::Palette readPalette() const;
    EditorUiLayout::Welcome readWelcome() const;
    TitleButtonSpec readTitleButton(const std::string& path) const;
    // Tabla { label, icon }; icon es opcional (boton solo texto).
    LabeledIcon readLabeledIcon(const std::string& path) const;

    QString string(const std::string& path) const;
    QSize size(const std::string& path) const;
    // [izquierda, arriba, derecha, abajo], sin negativos.
    QMargins margins(const std::string& path) const;
    // [r, g, b, a] en 0..255.
    QColor color(const std::string& path) const;
    // Enteros sin negativos.
    QList<int> intList(const std::string& path) const;

    const tomlcfg::TomlDocument& doc_;
    worldmodel::FieldReader fields_;
    worldmodel::WorldVocabulary vocabulary_;
    std::map<std::string, QColor EditorUiConfig::OverlayColors::*> colorKeys_;
    std::map<std::string, worldmodel::RejectionKind> rejectionKeys_;
    std::map<std::string, UiText> textKeys_;
    std::map<std::string, DocumentOperation> operationKeys_;
    std::map<std::string, EditorTool> toolKeys_;
};
