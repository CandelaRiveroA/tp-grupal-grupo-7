#include "SavedCharacterFinder.h"

std::optional<SavePlayer> SavedCharacterFinder::find(const std::vector<SaveSummary>& saves,
                                                     const std::string& code) const {
    if (code.empty()) {
        return std::nullopt;
    }
    for (const SaveSummary& save: saves) {
        if (save.codeMatch == code && !save.players.empty()) {
            return save.players.front();
        }
    }
    return std::nullopt;
}
