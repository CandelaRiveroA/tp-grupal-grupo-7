#include "Application.h"

#include <QFile>
#include <QFontDatabase>
#include <QIcon>
#include <QMessageBox>
#include <QString>
#include <QtGlobal>
#include <cstdlib>
#include <exception>
#include <map>
#include <memory>
#include <optional>
#include <utility>

#include "core/Constants.h"
#include "core/PlaySession.h"
#include "game/GameClient.h"
#include "game/NetworkGameClient.h"
#include "qt/LobbyWindow.h"
#include "sdl/audio/MusicPlayer.h"
#include "sdl/log/Logger.h"
#include "world/AmbienceConfigLoader.h"
#include "world/AudioKeys.h"
#include "world/CharacterCatalog.h"
#include "world/CharacterCatalogLoader.h"
#include "world/CharacterPaletteLoader.h"
#include "world/CharacterPalettes.h"
#include "world/ChatConfigLoader.h"
#include "world/CommunityCatalog.h"
#include "world/ConfigError.h"
#include "world/CreatureCatalog.h"
#include "world/CursorConfigLoader.h"
#include "world/DialogConfigLoader.h"
#include "world/HudOverlayConfigLoader.h"
#include "world/DigitCatalog.h"
#include "world/DigitConfigLoader.h"
#include "world/FontCatalog.h"
#include "world/Grid.h"
#include "world/InventoryConfigLoader.h"
#include "world/InventoryLayout.h"
#include "world/MapIdSetLoader.h"
#include "world/MapSceneAdapter.h"
#include "world/MarketCatalog.h"
#include "world/NpcCatalog.h"
#include "world/OverlayLoader.h"
#include "world/ObtainedBannerCatalog.h"
#include "world/ObtainedBannerConfigLoader.h"
#include "world/ObtainedSoundConfigLoader.h"
#include "world/PromptLayout.h"
#include "world/ResourceCatalog.h"
#include "world/ResourceConfigLoader.h"
#include "world/Scenario.h"
#include "world/SceneDescription.h"
#include "world/SettingsLayout.h"
#include "world/ToolOverlay.h"
#include "world/ToolOverlayLoader.h"
#include "world/VictoryLayout.h"
#include "world/WorldMapConfig.h"
#include "world/WorldMapLoader.h"
#include "world_model/MapRules.h"
#include "world_model/WorldRepository.h"

namespace core {

Application::Application(int& argc, char** argv):
        config_(kWindowWidth, kWindowHeight, kWindowTitle, core::assetPath(kWindowIconFile)),
        app_(argc, argv) {
    app_.setWindowIcon(QIcon(kWindowIconResource));
    loadFonts();
    loadStyleSheet();
}

void Application::loadFonts() {
    // StardewValley: pergaminos; Pixel Operator: el resto de los textos.
    for (const char* path: {":/fonts/stardew.ttf", ":/fonts/pixel_operator.ttf"}) {
        if (QFontDatabase::addApplicationFont(path) < 0) {
            qWarning("No se pudo registrar la fuente %s", path);
        }
    }
}

world::CharacterPalettes Application::loadPalettes() const {
    QFile paletteFile(core::kPalettesResource);
    if (!paletteFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw world::ConfigError(world::ConfigErrorKind::UnreadableInput, core::kPalettesResource);
    }
    return world::CharacterPaletteLoader().loadFromString(paletteFile.readAll().toStdString());
}

void Application::loadStyleSheet() {
    QFile file(":/ui.qss");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("No se pudo abrir el recurso :/ui.qss");
        return;
    }
    app_.setStyleSheet(QString::fromUtf8(file.readAll()));
}

int Application::run() {
    // Lobby y partida se alternan: abandonar la partida vuelve al lobby.
    while (true) {
        std::optional<SessionConfig> session;
        try {
            session = runLobby();
        } catch (const world::ConfigError& error) {
            const sdl::Logger logger;
            logger.error(error.what());
            return EXIT_FAILURE;
        }

        if (!session.has_value()) {
            return 0;
        }
        if (const std::optional<int> exitCode = runGame(std::move(*session))) {
            return *exitCode;
        }
    }
}

std::optional<SessionConfig> Application::runLobby() {
    const world::CharacterCatalog characters = world::CharacterCatalogLoader().loadFromFile(
            core::assetPath(core::kCharactersFile));
    const world::CharacterPalettes palettes = loadPalettes();

    sdl::MusicPlayer music;
    LobbyWindow lobby(config_, characters, palettes, &music);
    lobby.show();
    app_.exec();

    return lobby.result();
}

std::optional<int> Application::runGame(SessionConfig session) {
    const sdl::Logger logger;
    if (!session.connection.has_value()) {
        logger.error("No hay conexion con el servidor.");
        return EXIT_FAILURE;
    }
    try {
        world::CharacterCatalog characters = world::CharacterCatalogLoader().loadFromFile(
                core::assetPath(core::kCharactersFile));
        const world::NpcCatalog npcs(core::assetPath(core::kNpcsFile));
        const world::MarketCatalog market(core::assetPath(core::kMarketFile));
        const world::CommunityCatalog community(core::assetPath(core::kCommunityFile));
        const world::CharacterPalettes palettes = loadPalettes();
        // Los enemigos viven en su propio archivo (se fusionan sobre el
        // mismo catálogo): mantiene characters.toml chico (contrato §9).
        world::CharacterCatalogLoader().mergeFromFile(
                characters, core::assetPath(core::kEnemiesFile));
        const world::InventoryLayout inventory =
                world::InventoryConfigLoader().loadFromFile(core::assetPath(core::kInventoryFile));
        const world::ToolOverlayCatalog toolOverlay =
                world::ToolOverlayLoader().loadFromFile(core::assetPath(core::kToolsOverlayFile));
        const world::ResourceCatalog resources =
                world::ResourceConfigLoader().loadFromFile(core::assetPath(core::kResourcesFile));
        const world::ObtainedBannerCatalog banner =
                world::ObtainedBannerConfigLoader().loadFromFile(
                        core::assetPath(core::kObtainedBannerFile));
        const world::DigitCatalog digits =
                world::DigitConfigLoader().loadFromFile(core::assetPath(core::kDigitsFile));
        const world::CursorCatalog cursors =
                world::CursorConfigLoader().loadFromFile(core::assetPath(core::kCursorsFile));
        const world::DialogCatalog dialogs =
                world::DialogConfigLoader().loadFromFile(core::assetPath(core::kDialogsFile));
        const world::HudOverlayCatalog hudOverlays =
                world::HudOverlayConfigLoader().loadFromFile(
                        core::assetPath(core::kHudOverlaysFile));
        const world::HudOverlayCatalog lighting =
                world::HudOverlayConfigLoader().loadFromFile(
                        core::assetPath(core::kLightingFile));
        const world::MapIdSet unlitMaps = world::MapIdSetLoader().loadFromFile(
                core::assetPath(core::kLightingFile), world::kKeyUnlitMaps);
        // La fuente de texto y el prompt del popup: datos puros cuya
        // traducción vive en su constructor (mismo ConfigError del
        // catch único de este borde).
        const world::FontCatalog font(core::assetPath(core::kTextFile));
        const world::PromptLayout prompt(core::assetPath(core::kTextFile));
        const world::ChatLayout chat =
                world::ChatConfigLoader().loadFromFile(core::assetPath(core::kChatFile));
        const world::NoticeLayout notice(core::assetPath(core::kNoticeFile));
        const world::NameplateLayout nameplate(core::assetPath(core::kTextFile));
        const world::SettingsLayout settings(core::assetPath(core::kSettingsFile));
        const world::WorldMapConfig worldMap(core::assetPath(core::kWorldMapFile));
        const world::VictoryConfig victory(core::assetPath(core::kVictoryFile));
        const world::AmbienceCatalog ambience =
                world::AmbienceConfigLoader().loadFromFile(core::assetPath(core::kAmbienceFile));
        const world::ObtainedSoundCatalog obtainedSounds =
                world::ObtainedSoundConfigLoader().loadFromFile(
                        core::assetPath(core::kObtainedSoundsFile));
        const int toolUseDuration =
                characters.dataFor(world::CreatureKind::Player).toolUseDurationTicks();
        std::unique_ptr<game::NetworkGameClient> gameClient =
                createGameClient(std::move(*session.connection), characters, toolUseDuration,
                                 session.personaje);
        const std::string worldName = gameClient->worldName().empty()
                                             ? session.worldName
                                             : gameClient->worldName();
        std::string worldPath;
        std::string minimapDir;
        if (!worldName.empty()) {
            if (!worldmodel::MapRules().isValidWorldName(worldName)) {
                throw world::ConfigError(world::ConfigErrorKind::InvalidValue,
                                         worldName);
            }
            const worldmodel::WorldRepository worlds(core::kWorldsDir);
            worldPath = worlds.filePathFor(worldName);
            minimapDir = worlds.minimapDirFor(worldName);
            if (!worlds.exists(worldName)) {
                throw world::ConfigError(world::ConfigErrorKind::UnreadableInput,
                                         worldPath);
            }
        }
        if (worldPath.empty()) {
            throw world::ConfigError(world::ConfigErrorKind::MissingStructure, "worldName");
        }
        const worldmodel::World world = world::WorldMapLoader().loadFromFile(worldPath);
        world::WorldOverlay overlay;
        const std::string overlayPath = core::assetPath(core::kOverlayFile);
        if (QFile::exists(QString::fromStdString(overlayPath))) {
            overlay = world::OverlayLoader().loadFromFile(overlayPath);
        }
        if (world.maps.empty()) {
            throw world::ConfigError(world::ConfigErrorKind::MissingStructure, "maps");
        }
        const std::string initialMap = gameClient->initialMapId();
        world::SceneDescription scene = world::MapSceneAdapter(overlay).adapt(world, initialMap);
        world::Scenario scenario(config_, std::move(scene));
        sdl::MusicPlayer music;
        PlaySession playSession(config_, scenario, *gameClient, characters, npcs, market,
                                community, inventory,
                                toolOverlay, resources, banner, digits, cursors, dialogs, font,
                                prompt, chat, notice, nameplate, settings, worldMap, victory,
                                // Sin envoltura MockWorldClient: los enemigos
                                // ahora los manda el server por red, y este
                                // puntero apagado deja los disparadores de
                                // prueba (teclas de test) inertes.
                                hudOverlays, lighting, unlitMaps, palettes, ambience,
                                obtainedSounds, music, nullptr,
                                worldPath, initialMap, minimapDir);
        if (playSession.run()) {
            return std::nullopt;
        }
        return 0;
    } catch (const world::ConfigError& error) {
        logger.error(error.what());
        QMessageBox::critical(nullptr, "No se pudo cargar el mundo",
                              configErrorMessage(error));
        return EXIT_FAILURE;
    } catch (const std::exception& error) {
        logger.error(error.what());
        QMessageBox::critical(nullptr, "No se pudo iniciar la partida",
                              QString::fromUtf8(error.what()));
        return EXIT_FAILURE;
    }
}

QString Application::configErrorMessage(const world::ConfigError& error) const {
    const std::map<world::ConfigErrorKind, QString> messages = {
            {world::ConfigErrorKind::UnreadableInput, "No se pudo leer el mundo indicado"},
            {world::ConfigErrorKind::MissingStructure, "Falta una estructura requerida en el mundo"},
            {world::ConfigErrorKind::WrongType, "Un valor del mundo tiene un tipo incorrecto"},
            {world::ConfigErrorKind::InvalidValue, "El mundo contiene un valor invalido"},
            {world::ConfigErrorKind::UnmatchedEntry, "Hay una entrada de presentacion sin coincidencia"}};
    return QString("%1: %2")
            .arg(messages.at(error.kind()))
            .arg(QString::fromStdString(error.path()));
}

std::unique_ptr<game::NetworkGameClient> Application::createGameClient(
        Socket&& socket, const world::CharacterCatalog& characters,
        int toolUseDurationTicks, const std::string& characterName) const {
    return std::make_unique<game::NetworkGameClient>(std::move(socket), toolUseDurationTicks,
                                                     characters, characterName);
}

}  // namespace core
