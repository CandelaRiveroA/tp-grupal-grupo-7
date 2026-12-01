#pragma once

#include <array>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

#include "game/InputCommand.h"
#include "game/InventorySelector.h"
#include "game/MoveCommand.h"
#include "game/WalkPacer.h"
#include "world/CreatureCatalog.h"
#include "world/FurnitureFacing.h"
#include "world/Grid.h"
#include "world/ViewDirection.h"

namespace game {

class GameClient;

struct PlayerEvents {
    bool toolSwitched = false;
};

class PlayerController {
public:
    PlayerController(game::GameClient& client, const world::MoveCadence& cadence, int slotCount);

    PlayerEvents tick(int iteration, const std::optional<world::Direction>& pressed,
                      const std::vector<game::InputCommand>& commands);

    void interact();

    void useToward(const world::GridCell& target, const std::optional<world::Direction>& pressed);

    void walkTo(const world::GridCell& target);

    void place(const world::GridCell& cell, world::FurnitureFacing facing);

    int activeSlot() const;

private:
    void stepWalk();
    void handleUseTool(const std::optional<world::Direction>& pressed);
    void handleSelectSlot(const game::InputCommand& command);

    void useTool(world::Direction direction);

    bool hasActiveItem() const;

    std::optional<world::Direction> walkingDirection(
            const std::optional<world::Direction>& pressed);

    using WalkHandler = std::function<void()>;
    using CommandHandler =
            std::function<void(const game::InputCommand&, const std::optional<world::Direction>&)>;

    struct FacingOffset {
        int dx;
        int dy;
        world::Direction direction;
    };

    std::unordered_map<game::WalkIntent, WalkHandler> walkHandlers_;
    std::unordered_map<game::InputCommand::Kind, CommandHandler> commandHandlers_;

    game::GameClient& client_;
    MoveCommand moveCommand_;
    WalkPacer walkPacer_;
    InventorySelector inventorySelector_;
    int slotCount_;
    PlayerEvents events_;

    std::optional<world::GridCell> walkTarget_;

    std::array<FacingOffset, 4> facingOffsets_;
};

}  // namespace game
