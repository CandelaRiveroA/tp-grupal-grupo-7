#include "EditorUiConfig.h"

#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <functional>
#include <utility>
#include <vector>

#include "world_model/Constants.h"

EditorUiConfig::EditorUiConfig(Data data):
        data_(std::move(data)),
        rejectionArgs_{
                {worldmodel::RejectionKind::HostMapOnly, &EditorUiConfig::hostMapArg},
                {worldmodel::RejectionKind::CabinLimit, &EditorUiConfig::cabinLimitArg},
        } {}

const std::vector<EditorUiConfig::MarkerEntry>& EditorUiConfig::markers() const {
    return data_.markers;
}

const std::vector<EditorUiConfig::PortalEntry>& EditorUiConfig::portals() const {
    return data_.portals;
}

const std::vector<EditorUiConfig::PortalSizeOption>& EditorUiConfig::portalSizes() const {
    return data_.portalSizes;
}

const EditorUiConfig::OverlayColors& EditorUiConfig::colors() const { return data_.colors; }

const QString& EditorUiConfig::portalSpritePath() const { return data_.portalSpritePath; }

const QString& EditorUiConfig::portalArrivalSpritePath() const {
    return data_.portalArrivalSpritePath;
}

const QString& EditorUiConfig::defaultMarkerSpritePath() const {
    return data_.defaultMarkerSpritePath;
}

const EditorUiLayout& EditorUiConfig::layout() const { return data_.layout; }

EditorUiConfig::RejectionMessage EditorUiConfig::rejectionMessage(
        const worldmodel::PlacementRejection& rejection) const {
    RejectionMessage message = data_.rejections.at(rejection.kind);
    if (rejection.marker.has_value()) {
        const auto custom = data_.markerRejectionTexts.find({rejection.kind, *rejection.marker});
        if (custom != data_.markerRejectionTexts.end()) {
            message.text = custom->second;
        }
    }
    const auto arg = rejectionArgs_.find(rejection.kind);
    if (arg != rejectionArgs_.end()) {
        message.text = message.text.arg(std::invoke(arg->second, this, rejection));
    }
    return message;
}

// Una sola pasada: un valor que contenga "%1" (p. ej. un path) no se vuelve a reemplazar.
QString EditorUiConfig::text(UiText key, const QStringList& args) const {
    const QString& pattern = data_.texts.at(key);
    const QRegularExpression placeholder(QStringLiteral("%(\\d+)"));
    QString result;
    qsizetype last = 0;
    for (const QRegularExpressionMatch& match: placeholder.globalMatch(pattern)) {
        const qsizetype index = match.captured(1).toInt() - 1;
        result += pattern.mid(last, match.capturedStart() - last);
        result += index >= 0 && index < args.size() ? args.at(index) : match.captured(0);
        last = match.capturedEnd();
    }
    return result + pattern.mid(last);
}

const QString& EditorUiConfig::operationErrorTitle(DocumentOperation operation) const {
    return data_.operationErrors.at(operation);
}

QString EditorUiConfig::hostMapArg(const worldmodel::PlacementRejection& rejection) const {
    return QString::fromStdString(rejection.hostMapId);
}

QString EditorUiConfig::cabinLimitArg(const worldmodel::PlacementRejection& /*rejection*/) const {
    return QString::number(worldmodel::kMaxPlayers);
}
