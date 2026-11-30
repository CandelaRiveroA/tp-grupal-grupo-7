#include "AddExtraMapDialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <string>

#include "world_model/MapRules.h"
#include "world_model/ScenarioLibrary.h"
#include "world_model/World.h"

#include "ScenarioLabeler.h"

AddExtraMapDialog::AddExtraMapDialog(const worldmodel::ScenarioLibrary& library,
                                     const worldmodel::World& world,
                                     const worldmodel::MapRules& rules,
                                     const ScenarioLabeler& labeler, const EditorUiConfig& uiConfig,
                                     QWidget* parent):
        FramedDialog("Agregar mapa extra", uiConfig, parent),
        library_(library),
        world_(world),
        rules_(rules) {
    idEdit_ = new QLineEdit(frameWidget());
    idEdit_->setObjectName("editorField");

    scenarioCombo_ = new QComboBox(frameWidget());
    scenarioCombo_->setObjectName("editorCombo");
    for (const worldmodel::Scenario& entry: library.all()) {
        scenarioCombo_->addItem(labeler.label(entry), QString::fromStdString(entry.id));
    }

    connect(idEdit_, &QLineEdit::textChanged, this, &AddExtraMapDialog::refreshValid);
    connect(scenarioCombo_, &QComboBox::currentIndexChanged, this,
            &AddExtraMapDialog::refreshValid);

    auto* form = new QFormLayout;
    form->addRow("Id del mapa:", idEdit_);
    form->addRow("Escenario:", scenarioCombo_);
    addLayout(form);
    addValidityHint();
    addAcceptCancelRow("Agregar", "Cancelar")->setEnabled(false);
}

void AddExtraMapDialog::refreshValid() { setAcceptHint(hintFor(mapId())); }

QString AddExtraMapDialog::hintFor(const std::string& id) const {
    if (id.empty()) {
        return "El id no puede ser vacio.";
    }
    if (!rules_.isValidMapId(id)) {
        return "El id solo admite letras minusculas, numeros, '-' y '_'.";
    }
    if (rules_.find(id) != nullptr) {
        return "Ese id esta reservado para un mapa obligatorio.";
    }
    if (world_.maps.contains(id)) {
        return "Ya existe un mapa con ese id.";
    }
    if (scenarioCombo_->count() == 0) {
        return "No hay escenarios en la biblioteca.";
    }
    return {};
}

const worldmodel::Scenario* AddExtraMapDialog::scenario() const {
    return library_.find(scenarioCombo_->currentData().toString().toStdString());
}

std::string AddExtraMapDialog::mapId() const { return idEdit_->text().trimmed().toStdString(); }
