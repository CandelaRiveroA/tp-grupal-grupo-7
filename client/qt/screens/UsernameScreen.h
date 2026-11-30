#pragma once

#include <string>

#include "qt/screens/Screen.h"

class LobbyAssets;
class PromptForm;

class UsernameScreen: public Screen {
    Q_OBJECT

public:
    explicit UsernameScreen(const LobbyAssets& assets, QWidget* parent = nullptr);

    void onEnter() override;

signals:
    void usernameConfirmed(std::string username);

private:
    PromptForm* form_;
};
