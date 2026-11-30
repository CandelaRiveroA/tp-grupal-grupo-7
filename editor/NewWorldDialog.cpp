#include "NewWorldDialog.h"

#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <string>

#include "world_model/MapRules.h"
#include "world_model/WorldRepository.h"

NewWorldDialog::NewWorldDialog(const worldmodel::WorldRepository& worlds,
                               const worldmodel::MapRules& rules, const EditorUiConfig& uiConfig,
                               QWidget* parent):
        FramedDialog("Nuevo mundo", uiConfig, parent), worlds_(worlds), rules_(rules) {
    nameEdit_ = new QLineEdit(frameWidget());
    nameEdit_->setObjectName("editorField");
    nameEdit_->setPlaceholderText("Ej: Mi Granja 1");

    connect(nameEdit_, &QLineEdit::textEdited, this, &NewWorldDialog::refreshValid);

    auto* form = new QFormLayout;
    form->addRow("Nombre:", nameEdit_);
    addLayout(form);
    addValidityHint();
    addAcceptCancelRow("Crear mundo", "Cancelar")->setEnabled(false);
}

void NewWorldDialog::refreshValid() { setAcceptHint(hintFor(worldName())); }

QString NewWorldDialog::hintFor(const std::string& name) const {
    if (name.empty()) {
        return "El nombre no puede ser vacio.";
    }
    if (!rules_.isValidWorldName(name)) {
        return "El nombre no puede contener '/' ni '.' o '..' solo.";
    }
    if (worlds_.exists(name)) {
        return "Ya existe un mundo guardado con ese nombre.";
    }
    return {};
}

std::string NewWorldDialog::worldName() const { return nameEdit_->text().trimmed().toStdString(); }
