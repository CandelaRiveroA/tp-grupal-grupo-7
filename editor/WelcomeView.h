#pragma once

#include <QBasicTimer>
#include <QWidget>
#include <string>

#include "qt_theme/TitleBackdrop.h"

class EditorUiConfig;
class QHideEvent;
class QLabel;
class QListWidget;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;
class QTimerEvent;
class TitleButton;

namespace worldmodel {
class WorldRepository;
}

// Pantalla inicial del editor de mundos.
class WelcomeView: public QWidget {
    Q_OBJECT
public:
    WelcomeView(const worldmodel::WorldRepository& repository, const EditorUiConfig& uiConfig,
                QWidget* parent = nullptr);

    void refresh();

signals:
    void newWorldRequested();
    void openWorldRequested(const std::string& name);

protected:
    void paintEvent(QPaintEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    std::string selectedName() const;

    const worldmodel::WorldRepository& repository_;
    TitleBackdrop backdrop_;
    QBasicTimer cloudTimer_;
    QLabel* emptyLabel_ = nullptr;
    QListWidget* worlds_ = nullptr;
    TitleButton* openButton_ = nullptr;
};
