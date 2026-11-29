#include <memory>
#include <set>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "../server/commands/cmd/merchant_commands.h"
#include "../server/domain/entities/dropped_item.h"
#include "../server/domain/furniture/furniture.h"
#include "../server/domain/furniture/furniture_catalog.h"
#include "../server/domain/inventory/decoration_item.h"
#include "../server/domain/inventory/product.h"
#include "../server/domain/npc/robin.h"
#include "../server/world_view.h"
#include "common/common_protocol_receiver.h"
#include "common/common_protocol_sender.h"
#include "game/SettingsState.h"
#include "protocol/mock_socket.h"

namespace {

void player_with_furniture(World& world, uint16_t model, uint8_t capacity = 9) {
    world.set_active_scene("farm");
    world.add_player(1, std::make_unique<Player>(1, 3, 4, "farm"));
    world.get_player(1).get_inventory() = Inventory(capacity);
    ASSERT_TRUE(world.get_player(1).pick_up_item(std::make_unique<DecorationItem>(ItemID::DECORATION, model)));
}

std::vector<ServerFurniture> placed(const World& world) {
    std::vector<ServerFurniture> result;
    for (const auto& message: WorldView{}.sync(world, 1)) {
        if (const auto* piece = std::get_if<ServerFurniture>(&message)) result.push_back(*piece);
    }
    return result;
}

}  // namespace

TEST(FurnitureSessionTest, CatalogoCompletoRotaDeAOchoSinPerderModelos) {
    const auto& definitions = FurnitureCatalog::all();
    EXPECT_EQ(definitions.size(), 30u);
    Robin robin(1, 1);
    std::set<std::string> seen;
    for (unsigned day = 0; day < 5; ++day) {
        EXPECT_EQ(robin.get_sell_catalog().size(), 8u);
        for (const auto& [name, entry]: robin.get_sell_catalog()) {
            seen.insert(name);
            auto item = entry.make_item();
            ASSERT_NE(item, nullptr);
            const auto* definition = FurnitureCatalog::find(item->get_id(), item->get_model_id());
            ASSERT_NE(definition, nullptr);
            EXPECT_EQ(definition->content_id, name);
            EXPECT_EQ(entry.price, definition->price);
            EXPECT_EQ(content_id_for(*item), name);
        }
        robin.on_new_day();
    }
    EXPECT_EQ(seen.size(), definitions.size());
}

TEST(FurnitureSessionTest, CompraYOfertaDeRobinConservanPrecioModeloYHuellaDelInventario) {
    World world(12, 12);
    world.set_active_scene("town");
    world.add_player(1, std::make_unique<Player>(1, 1, 1, "town"));
    auto& player = world.get_player(1);
    player.set_gold(1000);
    player.get_inventory() = Inventory(9);
    auto shop = std::make_unique<Robin>(2, 1);
    Robin* robin = shop.get();
    for (unsigned i = 0; i < 5 && robin->get_sell_catalog().count("sillon_1") == 0; ++i) robin->on_new_day();
    world.place_merchant(std::move(shop));
    commands::MerchantCommands commands;
    const auto offer = commands.offer_for(world, 1);
    ASSERT_TRUE(offer.has_value());
    bool found = false;
    for (const auto& entry: offer->entries) {
        if (entry.content_id == "sillon_1") {
            EXPECT_EQ(entry.price, 400);
            EXPECT_EQ(entry.label, "sillon_1");
            found = true;
        }
    }
    EXPECT_TRUE(found);
    commands.comprar(world, 1, {"sillon_1", "1"});
    EXPECT_EQ(player.get_gold(), 600);
    ASSERT_NE(player.get_inventory().peek_item(0), nullptr);
    EXPECT_EQ(player.get_inventory().peek_item(0)->get_model_id(), 17);
    for (const auto& message: WorldView{}.sync(world, 1)) {
        if (const auto* slot = std::get_if<ServerInventorySlot>(&message)) {
            EXPECT_EQ(slot->content_id, "sillon_1");
            EXPECT_EQ(slot->footprint_columns, 3);
            EXPECT_EQ(slot->footprint_rows, 1);
        }
    }
}

TEST(FurnitureSessionTest, MesaValidaTodaLaHuellaYLiberaTodasLasCeldasAlRecogerla) {
    World world(12, 12);
    player_with_furniture(world, 1);
    world.add_player(2, std::make_unique<Player>(2, 5, 3, "farm"));
    world.place_furniture(1, 4, 4, 0, 0);
    EXPECT_TRUE(placed(world).empty());
    EXPECT_EQ(world.get_player(1).get_inventory().get_amount(0), 1);
    world.transfer_player(2, "farm", 10, 10);
    world.get_scene("farm").set_wall(5, 3, true);
    world.place_furniture(1, 4, 4, 0, 0);
    EXPECT_TRUE(placed(world).empty());
    world.get_scene("farm").set_wall(5, 3, false);
    world.place_furniture(1, 4, 4, 0, 0);
    ASSERT_EQ(placed(world).size(), 1u);
    EXPECT_EQ(placed(world)[0].content_id, "mesa_1");
    EXPECT_EQ(placed(world)[0].footprint_rows, 2);
    for (uint16_t x: {4, 5}) for (uint16_t y: {3, 4}) EXPECT_FALSE(world.get_scene("farm").can_walk_to(x, y));
    EXPECT_TRUE(world.get_scene("farm").can_walk_to(4, 2));
    world.grab_furniture(1, 4, 4);
    EXPECT_TRUE(placed(world).empty());
    for (uint16_t x: {4, 5}) for (uint16_t y: {3, 4}) EXPECT_TRUE(world.get_scene("farm").can_walk_to(x, y));
    ASSERT_NE(world.get_player(1).get_inventory().peek_item(0), nullptr);
    EXPECT_EQ(world.get_player(1).get_inventory().peek_item(0)->get_model_id(), 1);
    const auto pickups = world.take_pickups();
    ASSERT_EQ(pickups.size(), 1u);
    EXPECT_EQ(pickups[0].model_id, 1);
}

TEST(FurnitureSessionTest, SillonGiradoBloqueaSuHuellaYRechazaGirosNoDisponibles) {
    World world(12, 12);
    player_with_furniture(world, 17);
    world.place_furniture(1, 4, 4, 0, 2);
    EXPECT_TRUE(placed(world).empty());
    world.place_furniture(1, 4, 4, 0, 1);
    ASSERT_EQ(placed(world).size(), 1u);
    const auto piece = placed(world)[0];
    EXPECT_EQ(piece.facing, 1);
    EXPECT_EQ(piece.footprint_columns, 3);
    EXPECT_EQ(piece.footprint_rows, 1);
    EXPECT_EQ(piece.side_footprint_columns, 2);
    EXPECT_EQ(piece.side_footprint_rows, 2);
    for (uint16_t x: {4, 5}) for (uint16_t y: {3, 4}) EXPECT_FALSE(world.get_scene("farm").can_walk_to(x, y));
    EXPECT_TRUE(world.get_scene("farm").can_walk_to(4, 2));
}

TEST(FurnitureSessionTest, ColocacionFueraDelMapaODelAlcanceNoConsumeElMueble) {
    World world(12, 12);
    player_with_furniture(world, 17);
    world.transfer_player(1, "farm", 10, 4);
    world.place_furniture(1, 11, 4, 0, 0);
    EXPECT_TRUE(placed(world).empty());
    world.transfer_player(1, "farm", 3, 0);
    world.place_furniture(1, 4, 0, 0, 1);
    EXPECT_TRUE(placed(world).empty());
    world.place_furniture(1, 4, 8, 0, 0);
    EXPECT_TRUE(placed(world).empty());
    EXPECT_EQ(world.get_player(1).get_inventory().get_amount(0), 1);
}

TEST(FurnitureSessionTest, InventarioLlenoImpideRecogerMueblesSinBorrarlos) {
    World world(12, 12);
    player_with_furniture(world, 17, 1);
    world.place_furniture(1, 4, 4, 0, 0);
    ASSERT_TRUE(world.get_player(1).pick_up_item(std::make_unique<Product>(ItemID::EGG, 3, Quality::BASE)));
    world.grab_furniture(1, 4, 4);
    ASSERT_EQ(placed(world).size(), 1u);
    EXPECT_EQ(world.take_inventory_full(), (std::set<uint8_t>{1}));
    EXPECT_FALSE(world.get_scene("farm").can_walk_to(6, 4));
}

TEST(FurnitureSessionTest, DestruirConElPicoConservaModeloYLiberaLaHuella) {
    World world(12, 12);
    player_with_furniture(world, 17);
    world.place_furniture(1, 4, 4, 0, 0);
    const auto entities = world.get_scene("farm").get_entity_at(4, 4);
    ASSERT_EQ(entities.size(), 1u);
    entities[0]->interact(world.get_player(1), ToolType::PICKAXE, world);
    EXPECT_TRUE(placed(world).empty());
    EXPECT_TRUE(world.get_scene("farm").can_walk_to(6, 4));
    const auto dropped = world.get_scene("farm").get_entity_at(4, 4);
    ASSERT_EQ(dropped.size(), 1u);
    EXPECT_EQ(dropped[0]->get_model_id(), 17);
    for (const auto& message: WorldView{}.sync(world, 1)) {
        if (const auto* item = std::get_if<ServerDropped>(&message)) {
            EXPECT_EQ(item->content_id, "sillon_1");
        }
    }
    world.move_player(1, Direction::RIGHT);
    ASSERT_NE(world.get_player(1).get_inventory().peek_item(0), nullptr);
    EXPECT_EQ(world.get_player(1).get_inventory().peek_item(0)->get_model_id(), 17);
}

TEST(FurnitureSessionTest, ProtocoloConservaCodigoCapacidadHuellaYLimitesDeMensajes) {
    MockSocket socket;
    ProtocolSender sender(socket);
    sender.send_server_message(ServerSessionInfo{4, "mi granja"});
    sender.send_server_message(ServerFurniture{4, 5, "sillon_1", 1, true, false, 3, 1});
    sender.send_server_message(ServerSyncEnd{});
    socket.set_input(socket.sent_bytes());
    ProtocolReceiver receiver(socket);
    const auto session = std::get<ServerSessionInfo>(receiver.receive_server_message());
    EXPECT_EQ(session.capacity, 4);
    EXPECT_EQ(session.join_code, "mi granja");
    const auto furniture = std::get<ServerFurniture>(receiver.receive_server_message());
    EXPECT_EQ(furniture.footprint_columns, 3);
    EXPECT_EQ(furniture.footprint_rows, 1);
    EXPECT_EQ(furniture.facing, 1);
    EXPECT_TRUE(std::holds_alternative<ServerSyncEnd>(receiver.receive_server_message()));
}

TEST(FurnitureSessionTest, AjustesOcultanCodigoEnIndividualYPuedenMostrarloEnCooperativo) {
    game::SettingsState state({});
    EXPECT_FALSE(state.isMultiplayer());
    state.requestQr();
    EXPECT_FALSE(state.takeQrRequest());
    state.setQrCode("privado");
    EXPECT_TRUE(state.qrCode().empty());
    state.setMultiplayer(true);
    state.requestQr();
    EXPECT_TRUE(state.takeQrRequest());
    state.setQrCode("mi granja");
    state.close();
    state.toggle();
    EXPECT_EQ(state.qrCode(), "mi granja");
    state.setMultiplayer(false);
    EXPECT_TRUE(state.qrCode().empty());
    EXPECT_FALSE(state.takeQrRequest());
}

TEST(FurnitureSessionTest, CofreConContenidoOAbiertoNoSeRecogeYConservaSuOrientacion) {
    World world(12, 12);
    world.set_active_scene("farm");
    world.add_player(1, std::make_unique<Player>(1, 3, 4, "farm"));
    world.add_player(2, std::make_unique<Player>(2, 4, 5, "farm"));
    auto& inventory = world.get_player(1).get_inventory();
    inventory = Inventory(9);
    ASSERT_TRUE(inventory.add_item(std::make_unique<DecorationItem>(ItemID::CHEST, 1)));
    world.place_furniture(1, 4, 4, 0, 3);
    ASSERT_EQ(placed(world).size(), 1u);
    EXPECT_EQ(placed(world)[0].facing, 3);
    world.open_container(2, 4, 4);
    world.grab_furniture(1, 4, 4);
    EXPECT_EQ(placed(world).size(), 1u);
    world.close_container(2);
    const auto entities = world.get_scene("farm").get_entity_at(4, 4);
    ASSERT_EQ(entities.size(), 1u);
    Inventory* storage = entities[0]->container_inventory();
    ASSERT_NE(storage, nullptr);
    ASSERT_TRUE(storage->add_item(std::make_unique<Product>(ItemID::EGG, 3, Quality::BASE)));
    world.grab_furniture(1, 4, 4);
    EXPECT_EQ(placed(world).size(), 1u);
    storage->consume_item(0);
    world.grab_furniture(1, 4, 4);
    EXPECT_TRUE(placed(world).empty());
    EXPECT_EQ(inventory.peek_item(0)->get_id(), ItemID::CHEST);
}

TEST(FurnitureSessionTest, NoPermiteSuperponerOtroMuebleSobreUnaCeldaSecundaria) {
    World world(12, 12);
    player_with_furniture(world, 1);
    world.place_furniture(1, 4, 4, 0, 0);
    ASSERT_TRUE(world.get_player(1).pick_up_item(std::make_unique<DecorationItem>(ItemID::DECORATION, 24)));
    world.transfer_player(1, "farm", 6, 3);
    world.place_furniture(1, 5, 3, 0, 0);
    EXPECT_EQ(placed(world).size(), 1u);
    EXPECT_EQ(world.get_player(1).get_inventory().get_amount(0), 1);
}

TEST(FurnitureSessionTest, RobinRotaAlPasarElDiaTambienDentroDeLaCarpinteria) {
    worldmodel::World model;
    worldmodel::Map interior;
    interior.kind = worldmodel::MapKind::Carpentry;
    interior.width = 12;
    interior.height = 12;
    worldmodel::Marker marker;
    marker.kind = worldmodel::MarkerKind::MerchantRobin;
    marker.cell = {2, 2};
    interior.markers.push_back(marker);
    model.maps["carpentry"] = interior;
    World world(model);
    Merchant* robin = world.get_scene("carpentry").get_nearest_merchant(2, 3);
    ASSERT_NE(robin, nullptr);
    std::set<std::string> before;
    for (const auto& entry: robin->get_sell_catalog()) before.insert(entry.first);
    world.tick_day();
    std::set<std::string> after;
    for (const auto& entry: robin->get_sell_catalog()) after.insert(entry.first);
    EXPECT_EQ(after.size(), 8u);
    EXPECT_NE(before, after);
}
