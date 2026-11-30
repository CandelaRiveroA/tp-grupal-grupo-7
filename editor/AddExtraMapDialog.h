#pragma once

#include <string>

#include "FramedDialog.h"

class EditorUiConfig;
class QComboBox;
class QLineEdit;
class QString;
class ScenarioLabeler;

namespace worldmodel {
class MapRules;
struct Scenario;
class ScenarioLibrary;
struct World;
}  // namespace worldmodel

// Dialogo para agregar un mapa extra al mundo actual.
class AddExtraMapDialog: public FramedDialog {
    Q_OBJECT

public:
    AddExtraMapDialog(const worldmodel::ScenarioLibrary& library, const worldmodel::World& world,
                      const worldmodel::MapRules& rules, const ScenarioLabeler& labeler,
                      const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

    const worldmodel::Scenario* scenario() const;
    std::string mapId() const;

private:
    void refreshValid();
    QString hintFor(const std::string& id) const;

    const worldmodel::ScenarioLibrary& library_;
    const worldmodel::World& world_;
    const worldmodel::MapRules& rules_;
    QLineEdit* idEdit_ = nullptr;
    QComboBox* scenarioCombo_ = nullptr;
};
