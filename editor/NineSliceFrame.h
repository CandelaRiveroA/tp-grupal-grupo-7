#pragma once

#include <QMargins>
#include <QPixmap>
#include <QString>
#include <QWidget>

#include "qt_theme/NineSlice.h"

#include "EditorUiConfig.h"

class QPaintEvent;
class QResizeEvent;

// Marco de madera 9-slice escalado (pixel art nitido) que hace de panel:
// el que lo crea le pone un layout y sus hijos quedan dentro del borde.
class NineSliceFrame: public QWidget {
public:
    explicit NineSliceFrame(const FrameSpec& spec, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    static NineSlice loadFrame(const QString& resource, const QMargins& slice);
    void rebuild();

    NineSlice frame_;
    int scale_;
    QPixmap cached_;
};
