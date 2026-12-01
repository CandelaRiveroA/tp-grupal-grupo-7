#pragma once

#include <QPixmap>
#include <QWidget>
#include <optional>
#include <vector>

#include "common/model/draft/WorldSummary.h"

class LobbyAssets;
class QButtonGroup;
class QHBoxLayout;
class QPaintEvent;
class QVBoxLayout;

class WorldSelectorWidget: public QWidget {
    Q_OBJECT

public:
    explicit WorldSelectorWidget(const LobbyAssets& assets, QWidget* parent = nullptr);

    void setWorlds(const std::vector<WorldSummary>& worlds);
    std::optional<WorldSummary> selectedWorld() const;

signals:
    void worldSelected(WorldSummary world);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void clearButtons();
    // Columna nueva a la derecha; devuelve su layout (los botones van como hijos de ella).
    QVBoxLayout* makeColumn();

    const LobbyAssets& assets_;
    QPixmap panel_;
    QHBoxLayout* columns_;
    QButtonGroup* group_;
};
