#pragma once

#include <QString>
#include <QStringList>
#include <optional>

class EditorUiConfig;
class QWidget;

// Dialogos modales con marco de madera (avisos, confirmaciones y seleccion).
class EditorDialog {
public:
    EditorDialog(QWidget* parent, const EditorUiConfig& uiConfig);

    void info(const QString& title, const QString& text) const;
    bool confirm(const QString& title, const QString& text) const;
    std::optional<QString> pickItem(const QString& title, const QString& label,
                                    const QStringList& items) const;

private:
    QWidget* parent_ = nullptr;
    const EditorUiConfig& uiConfig_;
};
