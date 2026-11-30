#pragma once

#include <QIcon>
#include <QListWidget>
#include <QString>
#include <functional>
#include <vector>

#include "EditorUiConfig.h"

class QWidget;

// Lista en grilla IconMode con celdas uniformes ajustadas al texto completo sin recorte.
class PaletteListWidget: public QListWidget {
public:
    struct Card {
        QIcon icon;
        QString label;
        // Accion al elegir la tarjeta (la invoca ComboPalettePanel).
        std::function<void()> onPick;
    };

    PaletteListWidget(const QString& objectName, const EditorUiLayout::Palette& metrics,
                      QWidget* parent = nullptr);

    void setCards(const std::vector<Card>& cards);

private:
    EditorUiLayout::Palette metrics_;
};
