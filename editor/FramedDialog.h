#pragma once

#include <QDialog>
#include <QString>

class EditorUiConfig;
class NineSliceFrame;
class QLabel;
class QLayout;
class QPushButton;
class QVBoxLayout;
class QWidget;

// Dialogo base con marco 9-slice, cursor del tema y layout de contenido.
class FramedDialog: public QDialog {
    Q_OBJECT

public:
    enum class DefaultButton { Accept, Cancel };

    FramedDialog(const QString& title, const EditorUiConfig& uiConfig, QWidget* parent = nullptr);

    QWidget* frameWidget() const;
    void addLayout(QLayout* layout);
    void addWidget(QWidget* widget);
    QLabel* addText(const QString& text);
    // Etiqueta donde setAcceptHint muestra por que no se puede aceptar.
    QLabel* addValidityHint();
    // Fila con un unico boton de aceptar (default). Devuelve el boton de aceptar.
    QPushButton* addAcceptRow(const QString& acceptText);
    // Fila [Cancelar | Aceptar]. Devuelve el boton de aceptar.
    QPushButton* addAcceptCancelRow(const QString& acceptText, const QString& cancelText,
                                    DefaultButton defaultButton = DefaultButton::Accept);
    // Muestra el motivo en la etiqueta de validez y habilita aceptar solo si esta vacio.
    void setAcceptHint(const QString& hint);
    // Fija el tamano al sizeHint antes de abrir modal.
    int exec() override;

private:
    QPushButton* makeButton(const QString& text);

    NineSliceFrame* frame_ = nullptr;
    QVBoxLayout* contentLayout_ = nullptr;
    QPushButton* acceptButton_ = nullptr;
    QLabel* hintLabel_ = nullptr;
};
