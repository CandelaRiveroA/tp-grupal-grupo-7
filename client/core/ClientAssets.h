#pragma once

#include "core/ActionSoundTable.h"
#include "world/AmbienceCatalog.h"
#include "world/CharacterCatalog.h"
#include "world/CharacterPalettes.h"
#include "world/ChatLayout.h"
#include "world/CommunityCatalog.h"
#include "world/CursorCatalog.h"
#include "world/DayStageTable.h"
#include "world/DialogCatalog.h"
#include "world/DigitCatalog.h"
#include "world/FarmCatalogs.h"
#include "world/FontCatalog.h"
#include "world/HudOverlayCatalog.h"
#include "world/InventoryLayout.h"
#include "world/MapIdSet.h"
#include "world/MarketCatalog.h"
#include "world/NameplateLayout.h"
#include "world/NoticeLayout.h"
#include "world/NpcCatalog.h"
#include "world/ObtainedBannerCatalog.h"
#include "world/ObtainedSoundCatalog.h"
#include "world/PromptLayout.h"
#include "world/ResourceCatalog.h"
#include "world/SettingsLayout.h"
#include "world/SoundFileCatalog.h"
#include "world/ToolOverlay.h"
#include "world/VictoryLayout.h"
#include "world/WorldMapConfig.h"

namespace core {

// Todo lo que la partida lee de los archivos de datos (TOML): catálogos y
// layouts ya cargados y validados. Solo datos: lo arma ClientAssetsLoader y
// lo consume la sesión por referencia.
struct ClientAssets {
    world::CharacterCatalog characters;
    world::CharacterPalettes palettes;
    world::NpcCatalog npcs;
    world::MarketCatalog market;
    world::CommunityCatalog community;
    world::InventoryLayout inventory;
    world::ToolOverlayCatalog toolOverlay;
    world::ResourceCatalog resources;
    world::ObtainedBannerCatalog banner;
    world::DigitCatalog digits;
    world::CursorCatalog cursors;
    world::DialogCatalog dialogs;
    world::HudOverlayCatalog hudOverlays;
    world::HudOverlayCatalog lighting;
    world::MapIdSet unlitMaps;
    world::DayStageTable dayStages;
    world::FontCatalog font;
    world::PromptLayout prompt;
    world::ChatLayout chat;
    world::NoticeLayout notice;
    world::NameplateLayout nameplate;
    world::SettingsLayout settings;
    world::WorldMapConfig worldMap;
    world::VictoryConfig victory;
    world::AmbienceCatalog ambience;
    world::ObtainedSoundCatalog obtainedSounds;
    world::SoundFileCatalog sounds;
    ActionSoundTable actionSounds;
    // Cultivos, terreno y lugar de plantado.
    world::FarmCatalogs farm;
};

}  // namespace core
