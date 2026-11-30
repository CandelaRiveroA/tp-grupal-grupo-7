#include "EditorUiConfigReader.h"

#include <QFile>
#include <QIODevice>
#include <QRect>
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "world_model/FormatError.h"
#include "world_model/SerializerIO.h"

EditorUiConfigReader::EditorUiConfigReader(const tomlcfg::TomlDocument& doc):
        doc_(doc),
        fields_(doc),
        colorKeys_{
                {"grid_line", &EditorUiConfig::OverlayColors::gridLine},
                {"collision_base", &EditorUiConfig::OverlayColors::collisionBase},
                {"collision_object", &EditorUiConfig::OverlayColors::collisionObject},
                {"marker_border", &EditorUiConfig::OverlayColors::markerBorder},
                {"portal_border", &EditorUiConfig::OverlayColors::portalBorder},
                {"portal_fill", &EditorUiConfig::OverlayColors::portalFill},
                {"arrival_border", &EditorUiConfig::OverlayColors::arrivalBorder},
                {"arrival_fill", &EditorUiConfig::OverlayColors::arrivalFill},
                {"prefab_valid", &EditorUiConfig::OverlayColors::prefabValid},
                {"prefab_invalid", &EditorUiConfig::OverlayColors::prefabInvalid},
                {"marker_valid", &EditorUiConfig::OverlayColors::markerValid},
                {"marker_invalid", &EditorUiConfig::OverlayColors::markerInvalid},
                {"move_object_border", &EditorUiConfig::OverlayColors::moveObjectBorder},
                {"portal_preview_border", &EditorUiConfig::OverlayColors::portalPreviewBorder},
                {"portal_preview_fill", &EditorUiConfig::OverlayColors::portalPreviewFill},
                {"pick_target_border", &EditorUiConfig::OverlayColors::pickTargetBorder},
                {"pick_target_fill", &EditorUiConfig::OverlayColors::pickTargetFill},
        },
        rejectionKeys_{
                {"object_outside_map", worldmodel::RejectionKind::ObjectOutsideMap},
                {"portal_outside_map", worldmodel::RejectionKind::PortalOutsideMap},
                {"marker_outside_map", worldmodel::RejectionKind::MarkerOutsideMap},
                {"marker_needs_walkable", worldmodel::RejectionKind::MarkerNeedsWalkable},
                {"marker_not_allowed", worldmodel::RejectionKind::MarkerNotAllowed},
                {"host_map_only", worldmodel::RejectionKind::HostMapOnly},
                {"cabin_limit", worldmodel::RejectionKind::CabinLimit},
        },
        textKeys_{
                {"tab_prefabs", UiText::TabPrefabs},
                {"tab_portals", UiText::TabPortals},
                {"validation_title", UiText::ValidationTitle},
                {"pick_target_heading", UiText::PickTargetHeading},
                {"save_blocked_title", UiText::SaveBlockedTitle},
                {"save_blocked_text", UiText::SaveBlockedText},
                {"saved_title", UiText::SavedTitle},
                {"saved_text", UiText::SavedText},
                {"minimap_failed_title", UiText::MinimapFailedTitle},
                {"minimap_failed_text", UiText::MinimapFailedText},
                {"minimap_dir_failed", UiText::MinimapDirFailed},
                {"minimap_maps_failed", UiText::MinimapMapsFailed},
                {"replace_scenario_title", UiText::ReplaceScenarioTitle},
                {"no_scenarios", UiText::NoScenarios},
                {"replace_scenario_prompt", UiText::ReplaceScenarioPrompt},
                {"replace_scenario_confirm", UiText::ReplaceScenarioConfirm},
                {"replace_scenario_mandatory_suffix", UiText::ReplaceScenarioMandatorySuffix},
                {"discard_changes_title", UiText::DiscardChangesTitle},
                {"discard_changes_text", UiText::DiscardChangesText},
                {"remove_extra_map_title", UiText::RemoveExtraMapTitle},
                {"remove_extra_map_text", UiText::RemoveExtraMapText},
                {"link_portal_title", UiText::LinkPortalTitle},
                {"link_portal_prompt", UiText::LinkPortalPrompt},
                {"scenario_label", UiText::ScenarioLabel},
        },
        operationKeys_{
                {"open_world", DocumentOperation::OpenWorld},
                {"create_world", DocumentOperation::CreateWorld},
                {"save", DocumentOperation::Save},
                {"add_map", DocumentOperation::AddMap},
                {"replace_scenario", DocumentOperation::ReplaceScenario},
        },
        toolKeys_{
                {"navigate", EditorTool::Navigate},
                {"place", EditorTool::Place},
                {"erase", EditorTool::Erase},
                {"move", EditorTool::Move},
        } {}

EditorUiConfig EditorUiConfigReader::fromResource(const QString& resourcePath) {
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw worldmodel::FormatError(worldmodel::FormatErrorKind::UnreadableInput,
                                      resourcePath.toStdString());
    }
    return worldmodel::SerializerIO::load<EditorUiConfig, EditorUiConfigReader>(
            QString::fromUtf8(file.readAll()).toStdString(), tomlcfg::TomlDocument::Source::Text);
}

EditorUiConfig EditorUiConfigReader::read() const {
    fields_.readFormatVersion();
    EditorUiConfig::Data data;
    data.portalSpritePath = string("sprites.portal");
    data.portalArrivalSpritePath = string("sprites.portal_arrival");
    data.defaultMarkerSpritePath = string("sprites.default_marker");
    data.colors = readColors();
    readMarkers(data);
    data.portals = readPortals();
    data.portalSizes = readPortalSizes();
    data.rejections = readRejections();
    data.texts = readTexts();
    data.operationErrors = readOperationErrors();
    data.layout = readLayout();
    return EditorUiConfig(std::move(data));
}

EditorUiConfig::OverlayColors EditorUiConfigReader::readColors() const {
    EditorUiConfig::OverlayColors colors;
    for (const auto& [key, field]: colorKeys_) {
        colors.*field = color(fields_.join("colors", key));
    }
    return colors;
}

void EditorUiConfigReader::readMarkers(EditorUiConfig::Data& data) const {
    const std::size_t count = doc_.arraySize("markers");
    for (std::size_t i = 0; i < count; ++i) {
        const std::string path = fields_.idx("markers", i);
        const std::string kindPath = fields_.join(path, "kind");
        const std::optional<worldmodel::MarkerKind> kind =
                vocabulary_.markerKindFrom(doc_.getString(kindPath));
        if (!kind.has_value()) {
            throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, kindPath);
        }
        EditorUiConfig::MarkerEntry entry;
        entry.kind = *kind;
        entry.category = doc_.getString(fields_.join(path, "category"));
        entry.label = string(fields_.join(path, "label"));
        entry.spritePath = string(fields_.join(path, "sprite"));
        const std::string notAllowedPath = fields_.join(path, "not_allowed_text");
        if (doc_.hasKey(notAllowedPath)) {
            data.markerRejectionTexts[{worldmodel::RejectionKind::MarkerNotAllowed, *kind}] =
                    string(notAllowedPath);
        }
        const std::string rectPath = fields_.join(path, "sprite_rect");
        if (doc_.hasKey(rectPath)) {
            const std::array<int, 4> rect = doc_.getIntArray<4>(rectPath);
            entry.spriteRect = QRect(rect[0], rect[1], rect[2], rect[3]);
        }
        data.markers.push_back(entry);
    }
}

std::vector<EditorUiConfig::PortalEntry> EditorUiConfigReader::readPortals() const {
    std::vector<EditorUiConfig::PortalEntry> portals;
    const std::size_t count = doc_.arraySize("portals");
    for (std::size_t i = 0; i < count; ++i) {
        const std::string path = fields_.idx("portals", i);
        const std::string kindPath = fields_.join(path, "kind");
        const std::optional<worldmodel::PortalKind> kind =
                vocabulary_.portalKindFrom(doc_.getString(kindPath));
        if (!kind.has_value()) {
            throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, kindPath);
        }
        portals.push_back({*kind, string(fields_.join(path, "label"))});
    }
    return portals;
}

std::vector<EditorUiConfig::PortalSizeOption> EditorUiConfigReader::readPortalSizes() const {
    const std::size_t count = doc_.arraySize("portal_sizes");
    if (count == 0) {
        throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, "portal_sizes");
    }
    std::vector<EditorUiConfig::PortalSizeOption> sizes;
    for (std::size_t i = 0; i < count; ++i) {
        const std::string path = fields_.idx("portal_sizes", i);
        const auto [width, height] = fields_.readPositiveSize(fields_.join(path, "size"));
        sizes.push_back({string(fields_.join(path, "label")), width, height});
    }
    return sizes;
}

std::map<worldmodel::RejectionKind, EditorUiConfig::RejectionMessage>
        EditorUiConfigReader::readRejections() const {
    std::map<worldmodel::RejectionKind, EditorUiConfig::RejectionMessage> rejections;
    for (const auto& [key, kind]: rejectionKeys_) {
        const std::string path = fields_.join("rejections", key);
        rejections[kind] = {string(fields_.join(path, "title")),
                            string(fields_.join(path, "text"))};
    }
    return rejections;
}

std::map<UiText, QString> EditorUiConfigReader::readTexts() const {
    std::map<UiText, QString> texts;
    for (const auto& [key, text]: textKeys_) {
        texts[text] = string(fields_.join("messages", key));
    }
    return texts;
}

std::map<DocumentOperation, QString> EditorUiConfigReader::readOperationErrors() const {
    std::map<DocumentOperation, QString> titles;
    for (const auto& [key, operation]: operationKeys_) {
        titles[operation] = string(fields_.join("operation_errors", key));
    }
    return titles;
}

EditorUiLayout EditorUiConfigReader::readLayout() const {
    return {
            {string("window.title"), string("window.icon")},
            {string("frame.sprite"), margins("frame.slice"),
             fields_.readPositiveInt("frame.scale")},
            readWorkspace(),
            readCanvas(),
            readPalette(),
            readWelcome(),
            {
                    readLabeledIcon("tree.exteriors"),
                    readLabeledIcon("tree.interiors"),
                    readLabeledIcon("tree.dungeons"),
                    readLabeledIcon("tree.extras"),
            },
    };
}

EditorUiLayout::Workspace EditorUiConfigReader::readWorkspace() const {
    return {
            intList("workspace.body_splitter_sizes"),
            size("workspace.validation_dialog_size"),
            fields_.readPositiveInt("workspace.top_bar_spacing"),
            readTools(),
            readLabeledIcon("workspace.maps"),
            readLabeledIcon("workspace.collision"),
            readLabeledIcon("workspace.zoom_out"),
            readLabeledIcon("workspace.zoom_reset"),
            readLabeledIcon("workspace.zoom_in"),
            readLabeledIcon("workspace.back"),
            readLabeledIcon("workspace.validate"),
            readLabeledIcon("workspace.save"),
    };
}

std::vector<ToolButtonSpec> EditorUiConfigReader::readTools() const {
    std::vector<ToolButtonSpec> tools;
    const std::size_t count = doc_.arraySize("tools");
    for (std::size_t i = 0; i < count; ++i) {
        const std::string path = fields_.idx("tools", i);
        const std::string toolPath = fields_.join(path, "tool");
        const auto tool = toolKeys_.find(doc_.getString(toolPath));
        const bool repeated =
                tool != toolKeys_.end() &&
                std::any_of(tools.begin(), tools.end(),
                            [&](const ToolButtonSpec& spec) { return spec.tool == tool->second; });
        if (tool == toolKeys_.end() || repeated) {
            throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, toolPath);
        }
        tools.push_back({tool->second, readLabeledIcon(path)});
    }
    return tools;
}

EditorUiLayout::Canvas EditorUiConfigReader::readCanvas() const {
    const std::string opacityPath = "canvas.ghost_opacity";
    const double opacity = doc_.getDouble(opacityPath);
    if (opacity < 0.0 || opacity > 1.0) {
        throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, opacityPath);
    }
    return {string("canvas.background"), opacity};
}

EditorUiLayout::Palette EditorUiConfigReader::readPalette() const {
    return {
            margins("palette.margins"),
            fields_.readPositiveInt("palette.icon_size"),
            fields_.readPositiveInt("palette.cell_width"),
            fields_.readPositiveInt("palette.min_cell_height"),
            fields_.readPositiveInt("palette.text_inset"),
            fields_.readPositiveInt("palette.cell_padding"),
            fields_.readPositiveInt("palette.item_spacing"),
            fields_.readPositiveInt("palette.portal_preview_cell_px"),
    };
}

EditorUiLayout::Welcome EditorUiConfigReader::readWelcome() const {
    return {
            string("welcome.title"),
            string("welcome.empty_text"),
            margins("welcome.panel_padding"),
            margins("welcome.margins"),
            fields_.readPositiveInt("welcome.spacing"),
            readTitleButton("welcome.open"),
            readTitleButton("welcome.create"),
    };
}

TitleButtonSpec EditorUiConfigReader::readTitleButton(const std::string& path) const {
    return {
            string(fields_.join(path, "label")),
            string(fields_.join(path, "normal")),
            string(fields_.join(path, "hover")),
    };
}

LabeledIcon EditorUiConfigReader::readLabeledIcon(const std::string& path) const {
    const std::string iconPath = fields_.join(path, "icon");
    return {string(fields_.join(path, "label")),
            doc_.hasKey(iconPath) ? string(iconPath) : QString()};
}

QString EditorUiConfigReader::string(const std::string& path) const {
    return QString::fromStdString(doc_.getString(path));
}

QSize EditorUiConfigReader::size(const std::string& path) const {
    const auto [width, height] = fields_.readPositiveSize(path);
    return QSize(width, height);
}

QMargins EditorUiConfigReader::margins(const std::string& path) const {
    const std::array<int, 4> values = doc_.getIntArray<4>(path);
    const bool negative =
            std::any_of(values.begin(), values.end(), [](int value) { return value < 0; });
    if (negative) {
        throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, path);
    }
    return QMargins(values[0], values[1], values[2], values[3]);
}

QColor EditorUiConfigReader::color(const std::string& path) const {
    const std::array<int, 4> rgba = doc_.getIntArray<4>(path);
    if (std::any_of(rgba.begin(), rgba.end(),
                    [](int channel) { return channel < 0 || channel > 255; })) {
        throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, path);
    }
    return QColor(rgba[0], rgba[1], rgba[2], rgba[3]);
}

QList<int> EditorUiConfigReader::intList(const std::string& path) const {
    QList<int> values;
    for (const int value: doc_.getIntArray(path)) {
        if (value < 0) {
            throw worldmodel::FormatError(worldmodel::FormatErrorKind::InvalidValue, path);
        }
        values << value;
    }
    return values;
}
