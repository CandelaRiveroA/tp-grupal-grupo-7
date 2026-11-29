#include <memory>
#include <stdexcept>

#include <gtest/gtest.h>

#include "../server/domain/furniture/furniture_catalog.h"
#include "../server/domain/inventory/decoration_item.h"
#include "../server/world_view.h"
#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "game/CarrySelection.h"
#include "protocol/mock_socket.h"
#include "world/ContentCatalog.h"
#include "world/FurnitureFootprint.h"
#include "world/FurnitureViews.h"

TEST(FurnitureSideFootprintTest, LosTresSillonesUsanTresPorUnoDeFrenteYDosPorDosDeCostado) {
    for (uint16_t model: {17, 18, 19}) {
        const auto* def = FurnitureCatalog::find(ItemID::DECORATION, model);
        ASSERT_NE(def, nullptr);
        EXPECT_EQ(def->footprint(0), (std::pair<uint8_t, uint8_t>{3, 1}));
        EXPECT_EQ(def->footprint(1), (std::pair<uint8_t, uint8_t>{2, 2}));
        EXPECT_EQ(def->footprint(3), (std::pair<uint8_t, uint8_t>{2, 2}));
    }
    const auto* chair = FurnitureCatalog::find(ItemID::DECORATION, 9);
    ASSERT_NE(chair, nullptr);
    EXPECT_EQ(chair->footprint(1), (std::pair<uint8_t, uint8_t>{1, 1}));
}

TEST(FurnitureSideFootprintTest, InventarioContenedorYMuebleConservanLaHuellaLateralPorProtocolo) {
    MockSocket socket;
    ProtocolSender sender(socket);
    const ServerInventorySlot slot{0, 1, "sillon_1", true, 1, 3, 1, 2, 2};
    sender.send_server_message(slot);
    ServerContainerState storage;
    storage.open = true;
    storage.x = 4;
    storage.y = 4;
    storage.inventory_slots.push_back(slot);
    sender.send_server_message(storage);
    sender.send_server_message(ServerFurniture{4, 5, "sillon_1", 1, true, false, 3, 1, 2, 2});
    sender.send_server_message(ServerSyncEnd{});
    socket.set_input(socket.sent_bytes());
    ProtocolReceiver receiver(socket);
    const auto inventory = std::get<ServerInventorySlot>(receiver.receive_server_message());
    EXPECT_EQ(inventory.side_footprint_columns, 2);
    EXPECT_EQ(inventory.side_footprint_rows, 2);
    const auto container = std::get<ServerContainerState>(receiver.receive_server_message());
    ASSERT_EQ(container.inventory_slots.size(), 1u);
    EXPECT_EQ(container.inventory_slots[0].side_footprint_columns, 2);
    EXPECT_EQ(container.inventory_slots[0].side_footprint_rows, 2);
    const auto piece = std::get<ServerFurniture>(receiver.receive_server_message());
    EXPECT_EQ(piece.footprint_columns, 3);
    EXPECT_EQ(piece.side_footprint_columns, 2);
    EXPECT_EQ(piece.side_footprint_rows, 2);
    EXPECT_TRUE(std::holds_alternative<ServerSyncEnd>(receiver.receive_server_message()));
}

TEST(FurnitureSideFootprintTest, ProtocoloRechazaUnaHuellaLateralIncompleta) {
    MockSocket socket;
    ProtocolSender sender(socket);
    sender.send_server_message(ServerInventorySlot{0, 1, "sillon_1", true, 1, 3, 1, 2, 0});
    socket.set_input(socket.sent_bytes());
    ProtocolReceiver receiver(socket);
    EXPECT_THROW(receiver.receive_server_message(), std::invalid_argument);
}

TEST(FurnitureSideFootprintTest, VistaPreviaYCeldasOcupadasUsanLaMismaReglaSinExcepcionesPorNombre) {
    const world::ContentCatalog content;
    const world::FurnitureViews views(content);
    const world::GridSpan front{3, 1};
    const std::optional<world::GridSpan> side{world::GridSpan{2, 2}};
    EXPECT_EQ(views.footprintOf(front, world::FurnitureFacing::Front, side).columns, 3);
    EXPECT_EQ(views.footprintOf(front, world::FurnitureFacing::Front, side).rows, 1);
    for (auto facing: {world::FurnitureFacing::Right, world::FurnitureFacing::Left}) {
        const auto footprint = views.footprintOf(front, facing, side);
        EXPECT_EQ(footprint.columns, 2);
        EXPECT_EQ(footprint.rows, 2);
        const auto cells = world::FurnitureFootprint(footprint).cellsAt({4, 5});
        ASSERT_EQ(cells.size(), 4u);
        EXPECT_EQ(cells[0].column, 4);
        EXPECT_EQ(cells[0].row, 5);
        EXPECT_EQ(cells[3].column, 5);
        EXPECT_EQ(cells[3].row, 4);
    }
    EXPECT_EQ(views.footprintOf(front, world::FurnitureFacing::Right).columns, 1);
    EXPECT_EQ(views.footprintOf(front, world::FurnitureFacing::Right).rows, 3);
}

TEST(FurnitureSideFootprintTest, CambiarElObjetoEnManoNoConservaLaHuellaLateralAnterior) {
    const world::ContentTraits traits;
    game::CarrySelection carry(traits);
    game::LocalWorldView view;
    game::ViewInventorySlot sofa{};
    sofa.slotIndex = 0;
    sofa.contentId = "sillon_1";
    sofa.count = 1;
    sofa.footprint = world::GridSpan{3, 1};
    sofa.sideFootprint = world::GridSpan{2, 2};
    view.inventory.push_back(sofa);
    carry.observe(view, 0);
    ASSERT_TRUE(carry.heldSideFootprint().has_value());
    EXPECT_EQ(carry.heldSideFootprint()->rows, 2);
    view.inventory[0].contentId = "cofre";
    view.inventory[0].footprint = world::GridSpan{1, 1};
    view.inventory[0].sideFootprint.reset();
    carry.observe(view, 0);
    EXPECT_FALSE(carry.heldSideFootprint().has_value());
    carry.observe(view, 1);
    EXPECT_FALSE(carry.heldFootprint().has_value());
    EXPECT_FALSE(carry.heldSideFootprint().has_value());
}

TEST(FurnitureSideFootprintTest, SnapshotDelServidorIncluyeLasDosHuellasDeLosSillones) {
    World world(12, 12);
    world.set_active_scene("farm");
    world.add_player(1, std::make_unique<Player>(1, 3, 4, "farm"));
    auto& inventory = world.get_player(1).get_inventory();
    inventory = Inventory(9);
    ASSERT_TRUE(inventory.add_item(std::make_unique<DecorationItem>(ItemID::DECORATION, 17)));
    for (const auto& message: WorldView{}.sync(world, 1)) {
        if (const auto* slot = std::get_if<ServerInventorySlot>(&message)) {
            EXPECT_EQ(slot->footprint_columns, 3);
            EXPECT_EQ(slot->footprint_rows, 1);
            EXPECT_EQ(slot->side_footprint_columns, 2);
            EXPECT_EQ(slot->side_footprint_rows, 2);
        }
    }
    world.place_furniture(1, 4, 4, 0, 1);
    unsigned placed = 0;
    for (const auto& message: WorldView{}.sync(world, 1)) {
        if (const auto* piece = std::get_if<ServerFurniture>(&message)) {
            EXPECT_EQ(piece->side_footprint_columns, 2);
            EXPECT_EQ(piece->side_footprint_rows, 2);
            ++placed;
        }
    }
    EXPECT_EQ(placed, 1u);
}
