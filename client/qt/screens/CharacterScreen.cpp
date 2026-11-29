#include "CharacterScreen.h"

#include <QAbstractButton>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QStyle>
#include <QVBoxLayout>
#include <QWidget>
#include <string>
#include <vector>

#include "common/model/draft/GameSelection.h"
#include "qt/services/CharacterLayerSource.h"
#include "qt/services/SessionService.h"
#include "qt/theme/CharacterRects.h"
#include "qt/theme/LobbyAssets.h"
#include "qt/theme/WorldSpriteRects.h"
#include "qt/widgets/CharacterAppearanceEditor.h"
#include "qt/widgets/InputBox.h"
#include "qt/widgets/WorldSelectorWidget.h"
#include "qt_theme/TitleButton.h"

CharacterScreen::CharacterScreen(const LobbyAssets& assets, SessionService* session,
                                 const CharacterLayerSource* source, QWidget* parent):
        Screen(parent),
        assets_(assets),
        session_(session),
        editor_(nullptr),
        content_(nullptr),
        worldLabel_(nullptr),
        worldPlayersLabel_(nullptr),
        worldSelector_(nullptr),
        characterName_(nullptr),
        gameName_(nullptr),
        create_(nullptr),
        backButton_(nullptr),
        status_(nullptr),
        states_(),
        errorMessages_(),
        modeSpecs_() {
    buildModeSpecs();
    editor_ = new CharacterAppearanceEditor(source, assets_, this);
    connect(editor_, &CharacterAppearanceEditor::appearanceChanged, this,
            &CharacterScreen::updateValidation);
    buildUi();

    connect(session_, &SessionService::gameCreated, this, &CharacterScreen::onCreated);
    connect(session_, &SessionService::gameJoined, this, &CharacterScreen::onJoined);
    connect(session_, &SessionService::sessionFailed, this, &CharacterScreen::onSessionFailed);

    resetDraft();
}

void CharacterScreen::startNewGame(const std::vector<WorldSummary>& worlds) {
    mode_ = Mode::NewGame;
    inviteCode_.clear();
    worldSelector_->setWorlds(worlds);
    world_ = worldSelector_->selectedWorld();
    resetDraft();
}

void CharacterScreen::onWorldSelected(WorldSummary world) {
    if (!modeSpecs_.at(mode_).showWorld) {
        return;
    }
    world_ = world;
    updateWorldInfo();
    updateValidation();
}

void CharacterScreen::startJoinGame(const std::string& inviteCode) {
    mode_ = Mode::JoinGame;
    inviteCode_ = inviteCode;
    world_ = std::nullopt;
    resetDraft();
}

void CharacterScreen::onEnter() {
    characterName_->setFocus();
    Screen::onEnter();
}

void CharacterScreen::onExit() {
    Screen::onExit();
    submitting_ = false;
}

std::optional<ScreenId> CharacterScreen::backTarget() const {
    return modeSpecs_.at(mode_).backTarget;
}

void CharacterScreen::buildModeSpecs() {
    modeSpecs_[Mode::NewGame] = ModeSpec{
            ScreenId::MainMenu, "Crear", "Creando partida...", "No se pudo crear la partida.", true,
    };
    modeSpecs_[Mode::JoinGame] = ModeSpec{
            ScreenId::JoinCode,
            "Aceptar",
            "Uniéndose a la partida...",
            "No se pudo unir a la partida.",
            false,
    };
}

void CharacterScreen::buildUi() {
    setObjectName("character");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(48, 24, 28, 12);
    root->setSpacing(8);

    // Ventana con toda la configuración, centrada sobre la pantalla.
    // El panel de madera es un QLabel con el pixmap
    auto* frame = new QLabel(this);
    frame->setPixmap(assets_.character().windowBox);
    frame->setFixedSize(CharacterRects::kWindowW, CharacterRects::kWindowH);
    frame->setObjectName("characterWindow");
    content_ = frame;
    auto* window = new QVBoxLayout(content_);
    window->setContentsMargins(CharacterRects::kWindowPad, CharacterRects::kWindowPad,
                               CharacterRects::kWindowPad, CharacterRects::kWindowPad - 4);
    window->setSpacing(16);

    auto* columns = new QHBoxLayout();
    columns->setSpacing(CharacterRects::kColumnGap);
    columns->addWidget(editor_->previewColumn(this), 0, Qt::AlignTop);
    columns->addWidget(makeFormColumn(), 0, Qt::AlignTop);
    window->addLayout(columns, 1);

    create_ = new TitleButton(assets_.character().okButton, assets_.character().okButtonHover,
                              "Crear", content_);
    create_->setObjectName("createButton");
    create_->setEnabled(false);
    connect(create_, &QAbstractButton::clicked, this, &CharacterScreen::submit);
    auto* createRow = new QHBoxLayout();
    createRow->addStretch();
    createRow->addWidget(create_);
    window->addLayout(createRow);

    worldSelector_ = new WorldSelectorWidget(assets_, this);
    connect(worldSelector_, &WorldSelectorWidget::worldSelected, this,
            &CharacterScreen::onWorldSelected);

    auto* centerRow = new QHBoxLayout();
    centerRow->setSpacing(WorldSpriteRects::kPanelGap);
    centerRow->addStretch();
    centerRow->addWidget(content_, 0, Qt::AlignTop);
    centerRow->addWidget(worldSelector_, 0, Qt::AlignTop);
    centerRow->addStretch();
    root->addStretch();
    root->addLayout(centerRow);
    root->addStretch();

    status_ = new QLabel(this);
    status_->setObjectName("screenStatus");
    status_->setAlignment(Qt::AlignCenter);
    status_->setWordWrap(true);
    status_->setVisible(false);
    root->addWidget(status_);
    states_.bind(ScreenState::Loading, status_);
    states_.bind(ScreenState::Error, status_);

    backButton_ = addBackButton(root, assets_);
}

QLineEdit* CharacterScreen::makeInputRow(QVBoxLayout* layout, QWidget* parent, const QString& label,
                                         const QString& objectName, int maxLength) {
    auto* field = new QVBoxLayout();
    field->setSpacing(CharacterRects::kInputLabelGap);
    field->addWidget(new QLabel(label, parent));
    auto* box =
            new InputBox(assets_.character().inputBox,
                         QMargins(CharacterRects::kInputPadLeft, CharacterRects::kInputPadTop,
                                  CharacterRects::kInputPadRight, CharacterRects::kInputPadBottom),
                         parent);
    QLineEdit* edit = box->edit();
    edit->setObjectName(objectName);
    edit->setMaxLength(maxLength);
    field->addWidget(box, 0, Qt::AlignLeft);
    layout->addLayout(field);
    return edit;
}

QWidget* CharacterScreen::makeFormColumn() {
    auto* column = new QWidget(this);
    column->setObjectName("formColumn");
    column->setFixedWidth(CharacterRects::kFormColW);
    auto* layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    characterName_ = makeInputRow(layout, column, "Nombre", "characterInput",
                                  CharacterRects::kInputMaxChars);
    gameName_ = makeInputRow(layout, column, "Nombre de la granja", "gameInput",
                             CharacterRects::kInputMaxChars);

    auto* worldInfo = new QVBoxLayout();
    worldInfo->setContentsMargins(0, 0, 0, 0);
    worldInfo->setSpacing(4);

    worldLabel_ = new QLabel(column);
    worldLabel_->setObjectName("worldLabel");
    worldInfo->addWidget(worldLabel_);

    worldPlayersLabel_ = new QLabel(column);
    worldPlayersLabel_->setObjectName("worldPlayersLabel");
    auto* playersRow = new QHBoxLayout();
    playersRow->setContentsMargins(0, 0, 0, 0);
    playersRow->addWidget(worldPlayersLabel_);
    playersRow->addStretch();
    worldInfo->addLayout(playersRow);

    layout->addLayout(worldInfo);

    layout->addSpacing(8);
    layout->addWidget(editor_->sliderColumn(column));
    layout->addStretch();

    connect(characterName_, &QLineEdit::textChanged, this, [this](const QString& text) {
        selection_.characterName = text.trimmed().toStdString();
        updateValidation();
    });
    connect(gameName_, &QLineEdit::textChanged, this, [this](const QString& text) {
        selection_.gameName = text.trimmed().toStdString();
        updateValidation();
    });
    connect(characterName_, &QLineEdit::returnPressed, this, &CharacterScreen::submit);
    connect(gameName_, &QLineEdit::returnPressed, this, &CharacterScreen::submit);
    return column;
}

void CharacterScreen::updateValidation() { create_->setEnabled(!submitting_ && canSubmit()); }

void CharacterScreen::submit() {
    if (submitting_ || !canSubmit()) {
        return;
    }

    const ModeSpec& spec = modeSpecs_.at(mode_);
    if (!spec.showWorld) {
        submitting_ = true;
        showState(ScreenState::Loading, spec.loadingText);
        selection_.appearance = editor_->appearance();
        session_->joinGame(inviteCode_, username(), selection_.characterName,
                           selection_.appearance);
        return;
    }

    if (!world_.has_value()) {
        return;
    }

    submitting_ = true;
    showState(ScreenState::Loading, spec.loadingText);

    selection_.appearance = editor_->appearance();
    selection_.worldName = world_->name;

    GameSelection game;
    game.username = username();
    game.gameName = selection_.gameName;
    game.characterName = selection_.characterName;
    game.worldName = world_->name;
    game.appearance = selection_.appearance;
    session_->createGame(game);
}

void CharacterScreen::onCreated() {
    if (!submitting_) {
        // Llegó después de salir de la pantalla: no se entra al juego.
        return;
    }
    submitting_ = false;
    emit characterConfirmed(selection_);
}

void CharacterScreen::onJoined(const std::string& gameName, const std::string& worldName) {
    if (!submitting_) {
        return;
    }
    submitting_ = false;
    selection_.gameName = gameName;
    selection_.worldName = worldName;
    emit characterConfirmed(selection_);
}

void CharacterScreen::onSessionFailed(ServiceError error) {
    if (!submitting_) {
        return;
    }
    submitting_ = false;
    showState(ScreenState::Error,
              errorMessages_.textFor(error, modeSpecs_.at(mode_).fallbackError));
}

void CharacterScreen::updateWorldInfo() {
    const bool showWorld = modeSpecs_.at(mode_).showWorld;
    worldLabel_->setVisible(showWorld);
    if (!showWorld || !world_.has_value()) {
        worldLabel_->clear();
        worldPlayersLabel_->clear();
        worldPlayersLabel_->setVisible(false);
        return;
    }

    worldLabel_->setText(QString("Mundo: %1").arg(QString::fromStdString(world_->name)));

    if (world_->maxPlayers == 0) {
        worldPlayersLabel_->clear();
        worldPlayersLabel_->setVisible(false);
        return;
    }

    const QString text = world_->maxPlayers == 1 ?
                                 QString("Max. 1 jugador") :
                                 QString("Max. %1 jugadores").arg(world_->maxPlayers);
    worldPlayersLabel_->setText(text);
    worldPlayersLabel_->setVisible(true);
}

void CharacterScreen::resetDraft() {
    // En modo unirse el código lo ingresa el usuario en la pantalla previa y
    // se muestra read-only sin mezclar su valor con el nombre final.
    selection_ = CharacterSelection{};
    submitting_ = false;

    const ModeSpec& spec = modeSpecs_.at(mode_);
    characterName_->clear();
    gameName_->clear();

    gameName_->setReadOnly(!spec.showWorld);
    gameName_->style()->unpolish(gameName_);
    gameName_->style()->polish(gameName_);
    worldSelector_->setVisible(spec.showWorld);
    if (!spec.showWorld) {
        const QSignalBlocker blocker(gameName_);
        gameName_->setText(QString::fromStdString(inviteCode_));
    }

    updateWorldInfo();

    create_->setText(spec.submitText);
    create_->setToolTip(create_->text());

    showState(ScreenState::Ready, QString());
    editor_->setAppearance(selection_.appearance);
}

void CharacterScreen::showState(ScreenState state, const QString& message) {
    const bool busy = state == ScreenState::Loading;

    content_->setEnabled(!busy);
    worldSelector_->setEnabled(!busy);
    backButton_->setEnabled(!busy);
    create_->setEnabled(!busy && canSubmit());

    if (state != ScreenState::Ready) {
        status_->setText(message);
    }
    states_.setState(state);
}

bool CharacterScreen::canSubmit() const {
    if (!modeSpecs_.at(mode_).showWorld) {
        // Solo el personaje: la partida y el mundo ya están definidos.
        return !selection_.characterName.empty();
    }
    return world_.has_value() && !selection_.characterName.empty() && !selection_.gameName.empty();
}
