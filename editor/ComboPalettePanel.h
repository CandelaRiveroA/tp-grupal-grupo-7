#pragma once

#include <QString>
#include <QWidget>
#include <functional>
#include <vector>

#include "PaletteListWidget.h"

class EditorUiConfig;
class QComboBox;
class QListWidgetItem;

// Base de los paneles de paleta: selector superior y grilla de tarjetas; al hacer clic en una
// tarjeta invoca su onPick.
class ComboPalettePanel: public QWidget {
    Q_OBJECT

public:
    ComboPalettePanel(const QString& listObjectName, const EditorUiConfig& uiConfig,
                      QWidget* parent = nullptr);
    ComboPalettePanel(const ComboPalettePanel&) = delete;
    ComboPalettePanel& operator=(const ComboPalettePanel&) = delete;

    void clearSelection();

protected:
    QComboBox* combo() const;
    void setCards(const std::vector<PaletteListWidget::Card>& cards);

private:
    void onItemClicked(QListWidgetItem* item);

    // Propiedad de Qt via parent=this.
    QComboBox* combo_ = nullptr;
    PaletteListWidget* list_ = nullptr;
    std::vector<std::function<void()>> picks_;
};
