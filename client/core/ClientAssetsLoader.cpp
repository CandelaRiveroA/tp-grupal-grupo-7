#include "core/ClientAssetsLoader.h"

#include <utility>

#include "core/ActionSoundConfigLoader.h"
#include "core/Constants.h"
#include "core/FarmConstants.h"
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
#include "world/DayStageConfigLoader.h"
#include "world/DialogConfigLoader.h"
#include "world/DigitCatalog.h"
#include "world/DigitConfigLoader.h"
#include "world/FontCatalog.h"
#include "world/Grid.h"
#include "world/HudOverlayConfigLoader.h"
#include "world/InventoryConfigLoader.h"
#include "world/InventoryLayout.h"
#include "world/MapIdSetLoader.h"
#include "world/MapSceneAdapter.h"
#include "world/MarketCatalog.h"
#include "world/NpcCatalog.h"
#include "world/ObtainedBannerCatalog.h"
#include "world/ObtainedBannerConfigLoader.h"
#include "world/ObtainedSoundConfigLoader.h"
#include "world/OverlayLoader.h"
#include "world/PromptLayout.h"
#include "world/ResourceCatalog.h"
#include "world/ResourceConfigLoader.h"
#include "world/Scenario.h"
#include "world/SceneDescription.h"
#include "world/SettingsLayout.h"
#include "world/SoundConfigLoader.h"
#include "world/ToolOverlay.h"
#include "world/ToolOverlayLoader.h"
#include "world/VictoryLayout.h"
#include "world/WorldMapConfig.h"
#include "world/WorldMapLoader.h"

namespace core {

ClientAssets ClientAssetsLoader::load(world::CharacterPalettes palettes) const {
    world::CharacterCatalog characters =
            world::CharacterCatalogLoader().loadFromFile(core::assetPath(core::kCharactersFile));
    world::NpcCatalog npcs(core::assetPath(core::kNpcsFile));
    world::MarketCatalog market(core::assetPath(core::kMarketFile));
    world::CommunityCatalog community(core::assetPath(core::kCommunityFile));
    // Los enemigos viven en su propio archivo (se fusionan sobre el
    // mismo catálogo): mantiene characters.toml chico (contrato §9).
    world::CharacterCatalogLoader().mergeFromFile(characters, core::assetPath(core::kEnemiesFile));
    world::InventoryLayout inventory =
            world::InventoryConfigLoader().loadFromFile(core::assetPath(core::kInventoryFile));
    world::ToolOverlayCatalog toolOverlay =
            world::ToolOverlayLoader().loadFromFile(core::assetPath(core::kToolsOverlayFile));
    world::ResourceCatalog resources =
            world::ResourceConfigLoader().loadFromFile(core::assetPath(core::kResourcesFile));
    world::ObtainedBannerCatalog banner = world::ObtainedBannerConfigLoader().loadFromFile(
            core::assetPath(core::kObtainedBannerFile));
    world::DigitCatalog digits =
            world::DigitConfigLoader().loadFromFile(core::assetPath(core::kDigitsFile));
    world::CursorCatalog cursors =
            world::CursorConfigLoader().loadFromFile(core::assetPath(core::kCursorsFile));
    world::DialogCatalog dialogs =
            world::DialogConfigLoader().loadFromFile(core::assetPath(core::kDialogsFile));
    world::HudOverlayCatalog hudOverlays =
            world::HudOverlayConfigLoader().loadFromFile(core::assetPath(core::kHudOverlaysFile));
    world::HudOverlayCatalog lighting =
            world::HudOverlayConfigLoader().loadFromFile(core::assetPath(core::kLightingFile));
    world::MapIdSet unlitMaps = world::MapIdSetLoader().loadFromFile(
            core::assetPath(core::kLightingFile), world::kKeyUnlitMaps);
    // La fuente de texto y el prompt del popup: datos puros cuya
    // traducción vive en su constructor (mismo ConfigError del
    // catch único de este borde).
    world::FontCatalog font(core::assetPath(core::kTextFile));
    world::PromptLayout prompt(core::assetPath(core::kTextFile));
    world::ChatLayout chat =
            world::ChatConfigLoader().loadFromFile(core::assetPath(core::kChatFile));
    world::NoticeLayout notice(core::assetPath(core::kNoticeFile));
    world::NameplateLayout nameplate(core::assetPath(core::kTextFile));
    world::SettingsLayout settings(core::assetPath(core::kSettingsFile));
    world::WorldMapConfig worldMap(core::assetPath(core::kWorldMapFile));
    world::VictoryConfig victory(core::assetPath(core::kVictoryFile));
    world::AmbienceCatalog ambience =
            world::AmbienceConfigLoader().loadFromFile(core::assetPath(core::kAmbienceFile));
    world::ObtainedSoundCatalog obtainedSounds = world::ObtainedSoundConfigLoader().loadFromFile(
            core::assetPath(core::kObtainedSoundsFile));

    world::SoundFileCatalog sounds =
            world::SoundConfigLoader().loadFromFile(core::assetPath(core::kSoundsFile));

    ActionSoundTable actionSounds =
            ActionSoundConfigLoader().loadFromFile(core::assetPath(core::kActionSoundsFile));

    world::DayStageTable dayStages =
            world::DayStageConfigLoader().loadFromFile(core::assetPath(core::kLightingFile));

    world::FarmCatalogs farm(core::assetPath(core::kCropsFile), core::assetPath(core::kGroundFile),
                             core::assetPath(core::kBuildPlaceFile));

    return ClientAssets{std::move(characters),  std::move(palettes),
                        std::move(npcs),        std::move(market),
                        std::move(community),   std::move(inventory),
                        std::move(toolOverlay), std::move(resources),
                        std::move(banner),      std::move(digits),
                        std::move(cursors),     std::move(dialogs),
                        std::move(hudOverlays), std::move(lighting),
                        std::move(unlitMaps),   std::move(dayStages),
                        std::move(font),        std::move(prompt),
                        std::move(chat),        std::move(notice),
                        std::move(nameplate),   std::move(settings),
                        std::move(worldMap),    std::move(victory),
                        std::move(ambience),    std::move(obtainedSounds),
                        std::move(sounds),      std::move(actionSounds),
                        std::move(farm)};
}

}  // namespace core
