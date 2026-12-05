#ifndef MATCH_PERSISTENCE_H
#define MATCH_PERSISTENCE_H

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "../common/model/draft/CharacterAppearance.h"
#include "common/model/draft/SaveSummary.h"
#include "domain/inventory/item_types.h"
#include "domain/map/scene.h"
#include "domain/map/world.h"

#include "game_config.h"

struct SavedItemSlot {
    uint8_t slot_index = 0;
    ItemID item_id = ItemID::NONE;
    uint8_t amount = 0;
    Quality quality = Quality::BASE;
    uint16_t model_id = 0;  // Para DecorationItem
};

struct SavedPlayerData {
    std::string username;
    std::string character_name;
    CharacterAppearance appearance;
    uint8_t cabin_k = 1;
    SceneId home_scene;
    uint16_t home_x = 0;
    uint16_t home_y = 0;
    uint16_t gold = 0;
    uint16_t hp = 0;
    uint16_t max_hp = 0;
    uint16_t energy = 0;
    uint16_t max_energy = 0;
    std::vector<SavedItemSlot> inventory;
};

struct SavedMatchSummary {
    std::string code_match;
    std::string world_name;
    uint8_t day = 1;
    bool multiplayer = false;
    std::string character_name;
    CharacterAppearance appearance;
    std::vector<std::string> usernames;
    std::vector<std::string> character_names;
};

struct SavedMatchData {
    std::string code_match;
    std::string world_name;
    std::map<std::string, SavedPlayerData> players;
};

class MatchPersistence {
private:
    const std::filesystem::path saves_dir_;

    std::filesystem::path save_path_for(const std::string& code_match) const;
    void ensure_saves_dir() const;

public:
    explicit MatchPersistence(std::filesystem::path saves_dir = "saves");

    void save(const std::string& code_match, const std::string& world_name, const World& world,
              const std::map<std::string, SavedPlayerData>& players) const;

    // Aplica el estado guardado sobre un World ya construido desde el mapa base del editor.
    // Devuelve la metadata + jugadores guardados para que Match los reasigne al reconectarse.
    SavedMatchData load(const std::string& code_match, World& world) const;

    // Lista liviana de partidas guardadas en saves_dir_
    std::vector<SavedMatchSummary> list_saves() const;

    bool exists(const std::string& code_match) const;
    std::vector<SaveSummary> list_for(const std::string& username) const;

    // Helpers para convertir entre Player en memoria y SavedPlayerData.
    static SavedPlayerData snapshot_player(const std::string& username,
                                           const std::string& character_name, uint8_t cabin_k,
                                           const Player& player);
    static void restore_player(const SavedPlayerData& data, Player& player,
                               const GameConfig& config = GameConfig::defaults());
};

#endif  // MATCH_PERSISTENCE_H
