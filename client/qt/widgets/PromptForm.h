#pragma once

#include <QString>
#include <QWidget>
#include <string>

class InputBox;
class LobbyAssets;
class TitleButton;

// Pergamino + caja de texto + OK con validación no vacía y señal de envío.
// La QSS lo estila por #promptLabel y #promptInput.
class PromptForm: public QWidget {
    Q_OBJECT

public:
    PromptForm(const LobbyAssets& assets, const QString& prompt, QWidget* parent = nullptr);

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
