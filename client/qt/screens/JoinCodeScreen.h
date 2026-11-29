#pragma once

#include <string>

#include "qt/screens/Screen.h"

class LobbyAssets;
class PromptForm;
class QPaintEvent;

class JoinCodeScreen: public Screen {
    Q_OBJECT

public:
    explicit JoinCodeScreen(const LobbyAssets& assets, QWidget* parent = nullptr);

    void onEnter() override;

signals:
    void joinAccepted(std::string code);

private:
    PromptForm* form_;

    void paintEvent(QPaintEvent* event) override;
};
