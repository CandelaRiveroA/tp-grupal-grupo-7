#include "EditorDialog.h"

#include <QComboBox>
#include <QLabel>

#include "FramedDialog.h"

EditorDialog::EditorDialog(QWidget* parent, const EditorUiConfig& uiConfig):
        parent_(parent), uiConfig_(uiConfig) {}

void EditorDialog::info(const QString& title, const QString& text) const {
    FramedDialog dialog(title, uiConfig_, parent_);
    dialog.addText(text);
    dialog.addAcceptRow("Aceptar");
    dialog.exec();
}

bool EditorDialog::confirm(const QString& title, const QString& text) const {
    FramedDialog dialog(title, uiConfig_, parent_);
    dialog.addText(text);
    // Enter elige "No": las confirmaciones protegen acciones destructivas.
    dialog.addAcceptCancelRow("Si", "No", FramedDialog::DefaultButton::Cancel);
    return dialog.exec() == QDialog::Accepted;
}

std::optional<QString> EditorDialog::pickItem(const QString& title, const QString& label,
                                              const QStringList& items) const {
    FramedDialog dialog(title, uiConfig_, parent_);
    dialog.addText(label)->setWordWrap(false);
    auto* combo = new QComboBox(dialog.frameWidget());
    combo->setObjectName("editorCombo");
    combo->addItems(items);
    dialog.addWidget(combo);
    dialog.addAcceptCancelRow("Aceptar", "Cancelar");
    if (dialog.exec() != QDialog::Accepted) {
        return std::nullopt;
    }
    return combo->currentText();
}
