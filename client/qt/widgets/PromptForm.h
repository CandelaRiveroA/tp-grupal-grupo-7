#pragma once

#include <QString>
#include <QWidget>
#include <string>

class InputBox;
class LobbyAssets;
class QLabel;
class TitleButton;

// Pergamino + caja de texto + OK con validación no vacía y señal de envío.
class PromptForm: public QWidget {
    Q_OBJECT

public:
    PromptForm(const LobbyAssets& assets, const QString& prompt, const QString& promptObjectName,
               const QString& inputObjectName, QWidget* parent = nullptr);

    void focusInput();

signals:
    void submitted(std::string text);

private:
    InputBox* box_;
    TitleButton* ok_;

    bool canSubmit() const;
    void updateSubmitState();
    void submit();
};
