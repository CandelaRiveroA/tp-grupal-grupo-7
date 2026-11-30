#pragma once

#include <string>

#include "FramedDialog.h"

class EditorUiConfig;
class QLineEdit;
class QString;

namespace worldmodel {
class MapRules;
class WorldRepository;
}  // namespace worldmodel

// Dialogo para crear un mundo nuevo.
class NewWorldDialog: public FramedDialog {
    Q_OBJECT

public:
    NewWorldDialog(const worldmodel::WorldRepository& worlds, const worldmodel::MapRules& rules,
                   const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

    std::string worldName() const;

private:
    void refreshValid();
    QString hintFor(const std::string& name) const;

    const worldmodel::WorldRepository& worlds_;
    const worldmodel::MapRules& rules_;
    QLineEdit* nameEdit_ = nullptr;
};
