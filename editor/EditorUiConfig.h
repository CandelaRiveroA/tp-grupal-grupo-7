#pragma once

#include <QColor>
#include <QList>
#include <QMargins>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "world_model/Marker.h"
#include "world_model/PlacementRejection.h"
#include "world_model/Portal.h"

#include "DocumentOperation.h"
#include "EditorTool.h"

// Marco 9-slice: hoja de sprite, margenes de corte y escala entera de pixel art.
struct FrameSpec {
    QString sprite;
    QMargins slice;
    int scale = 1;
};

struct LabeledIcon {
    QString label;
    QString icon;
};

struct ToolButtonSpec {
    EditorTool tool = EditorTool::Navigate;
    LabeledIcon button;
};

struct TitleButtonSpec {
    QString label;
    QString normal;
    QString hover;
};

// Textos, iconos y metricas de widgets que QSS no cubre (las demas viven en editor.qss).
struct EditorUiLayout {
    struct Window {
        QString title;
        QString icon;
    };

    struct Workspace {
        QList<int> bodySplitterSizes;
        QSize validationDialogSize;
        // QLayout::addSpacing no tiene equivalente en QSS.
        int topBarSpacing = 0;
        std::vector<ToolButtonSpec> tools;
        LabeledIcon maps;
        LabeledIcon collision;
        LabeledIcon zoomOut;
        LabeledIcon zoomReset;
        LabeledIcon zoomIn;
        LabeledIcon back;
        LabeledIcon validate;
        LabeledIcon save;
    };

    struct Canvas {
        QString background;
        double ghostOpacity = 1.0;
    };

    struct Palette {
        QMargins margins;
        int iconSize = 0;
        int cellWidth = 0;
        int minCellHeight = 0;
        int textInset = 0;
        int cellPadding = 0;
        int itemSpacing = 0;
        int portalPreviewCellPx = 0;
    };

    struct Welcome {
        QString title;
        QString emptyText;
        QMargins panelPadding;
        QMargins margins;
        int spacing = 0;
        TitleButtonSpec open;
        TitleButtonSpec create;
    };

    struct Tree {
        LabeledIcon exteriors;
        LabeledIcon interiors;
        LabeledIcon dungeons;
        LabeledIcon extras;
    };

    Window window;
    FrameSpec frame;
    Workspace workspace;
    Canvas canvas;
    Palette palette;
    Welcome welcome;
    Tree tree;
};

// Textos de interfaz configurables; los %1, %2... los completa EditorUiConfig::text.
enum class UiText {
    TabPrefabs,
    TabPortals,
    ValidationTitle,
    PickTargetHeading,
    SaveBlockedTitle,
    SaveBlockedText,
    SavedTitle,
    SavedText,
    MinimapFailedTitle,
    MinimapFailedText,
    MinimapDirFailed,
    MinimapMapsFailed,
    ReplaceScenarioTitle,
    NoScenarios,
    ReplaceScenarioPrompt,
    ReplaceScenarioConfirm,
    ReplaceScenarioMandatorySuffix,
    DiscardChangesTitle,
    DiscardChangesText,
    RemoveExtraMapTitle,
    RemoveExtraMapText,
    LinkPortalTitle,
    LinkPortalPrompt,
    ScenarioLabel,
};

// Configuracion visual y catalogos de presentacion del editor (datos ya validados por
// EditorUiConfigReader).
class EditorUiConfig {
public:
    struct MarkerEntry {
        worldmodel::MarkerKind kind = worldmodel::MarkerKind::Bed;
        std::string category;
        QString label;
        QString spritePath;
        std::optional<QRect> spriteRect;
    };

    struct PortalEntry {
        worldmodel::PortalKind kind = worldmodel::PortalKind::Link;
        QString label;
    };

    struct PortalSizeOption {
        QString label;
        int width = 1;
        int height = 1;
    };

    struct OverlayColors {
        QColor gridLine;
        QColor collisionBase;
        QColor collisionObject;
        QColor markerBorder;
        QColor portalBorder;
        QColor portalFill;
        QColor arrivalBorder;
        QColor arrivalFill;
        QColor prefabValid;
        QColor prefabInvalid;
        QColor markerValid;
        QColor markerInvalid;
        QColor moveObjectBorder;
        QColor portalPreviewBorder;
        QColor portalPreviewFill;
        QColor pickTargetBorder;
        QColor pickTargetFill;
    };

    struct RejectionMessage {
        QString title;
        QString text;
    };

    struct Data {
        std::vector<MarkerEntry> markers;
        std::vector<PortalEntry> portals;
        std::vector<PortalSizeOption> portalSizes;
        OverlayColors colors;
        QString portalSpritePath;
        QString portalArrivalSpritePath;
        QString defaultMarkerSpritePath;
        std::map<worldmodel::RejectionKind, RejectionMessage> rejections;
        // Texto propio de un marcador para un tipo de rechazo (p. ej. la cama fuera de una cabana).
        std::map<std::pair<worldmodel::RejectionKind, worldmodel::MarkerKind>, QString>
                markerRejectionTexts;
        std::map<UiText, QString> texts;
        std::map<DocumentOperation, QString> operationErrors;
        EditorUiLayout layout;
    };

    explicit EditorUiConfig(Data data);

    const std::vector<MarkerEntry>& markers() const;
    const std::vector<PortalEntry>& portals() const;
    const std::vector<PortalSizeOption>& portalSizes() const;
    const OverlayColors& colors() const;
    const QString& portalSpritePath() const;
    const QString& portalArrivalSpritePath() const;
    const QString& defaultMarkerSpritePath() const;
    const EditorUiLayout& layout() const;

    RejectionMessage rejectionMessage(const worldmodel::PlacementRejection& rejection) const;
    // Texto con sus %1, %2... completados en orden por args.
    QString text(UiText key, const QStringList& args = {}) const;
    const QString& operationErrorTitle(DocumentOperation operation) const;

private:
    using RejectionArg =
            QString (EditorUiConfig::*)(const worldmodel::PlacementRejection& rejection) const;

    QString hostMapArg(const worldmodel::PlacementRejection& rejection) const;
    QString cabinLimitArg(const worldmodel::PlacementRejection& rejection) const;

    Data data_;
    std::map<worldmodel::RejectionKind, RejectionArg> rejectionArgs_;
};
