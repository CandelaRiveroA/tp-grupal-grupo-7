#include <gtest/gtest.h>
#include <memory>

#include "test_helpers.h"
#include "../server/domain/map/world.h"
#include "../server/domain/entities/player.h"
#include "world_model/WorldRepository.h"
#include "world_model/WorldValidator.h"
#include "../server/domain/entities/i_entity.h"
#include "../server/domain/inventory/product.h"
#include "../server/domain/inventory/item_types.h"
#include "../server/commands/commands.h"
#include "../common/common_constants.h"

//TODO : Modularizar la creacion de mundos y jugadores para no repetir tanto código en los tests

// MOCK: Entidad de prueba para simular rocas o árboles
class ParedSolida : public IEntity {
public:
    ParedSolida(uint16_t x, uint16_t y) : IEntity(x, y) {}
    
    // Lo más importante para el test: NO es caminable
    bool is_walkable() const override { return false; }
    void interact(Player& /*p*/, ToolType /*tool*/, World& /*w*/) override {}
    void update(World& /*w*/) override {}};

    TEST(WorldTest, JugadorSinHogarExplicitoUsaEscenaYPosicionInicial) {
        const Player player(1, 9, 7, "farm");

        EXPECT_EQ(player.get_home_scene(), "farm");
        EXPECT_EQ(player.get_home_x(), 9);
        EXPECT_EQ(player.get_home_y(), 7);
    }

TEST(WorldTest, JugadorSeMueveHaciaCeldaVacia) {
    World world(5, 5);
    
    auto player = std::make_unique<Player>(1, 2, 2);
    Player* p = player.get();
    world.add_player(1, std::move(player));

    // Movemos a la derecha (inicia caminando normal: 1 celda)
    world.move_player(1, Direction::RIGHT);

    // Debe haber avanzado una celda a (3, 2) y mirar a la derecha
    EXPECT_EQ(p->get_x(), 3);
    EXPECT_EQ(p->get_y(), 2);
    EXPECT_EQ(p->get_facing(), Direction::RIGHT);
}

TEST(WorldTest, JugadorGravementeHeridoSeMueveUnaCelda) {
    World world(5, 5);

    auto player = std::make_unique<Player>(1, 2, 2);
    Player* p = player.get();
    p->set_health(19);
    p->toggle_walking();
    world.add_player(1, std::move(player));

    world.move_player(1, Direction::RIGHT);

    EXPECT_EQ(p->get_x(), 3);
    EXPECT_EQ(p->get_y(), 2);
}

TEST(WorldTest, JugadorCon20PorCientoSeMueveDosCeldas) {
    World world(5, 5);

    auto player = std::make_unique<Player>(1, 2, 2);
    Player* p = player.get();
    p->set_health(20);
    p->toggle_walking();
    world.add_player(1, std::move(player));

    world.move_player(1, Direction::RIGHT);

    EXPECT_EQ(p->get_x(), 4);
    EXPECT_EQ(p->get_y(), 2);
}

TEST(WorldTest, AlternarModoWalkingReduceElMovimientoSinCambiarElDanio) {
    World world(5, 5);

    auto player = std::make_unique<Player>(1, 2, 2);
    Player* p = player.get();
    world.add_player(1, std::move(player));

    EXPECT_TRUE(p->is_walking());
    EXPECT_EQ(p->get_movement_steps(), 1);
    world.move_player(1, Direction::RIGHT);
    EXPECT_EQ(p->get_x(), 3);

    p->toggle_walking();
    p->set_position(2, 2);
    world.move_player(1, Direction::RIGHT);

    EXPECT_FALSE(p->is_walking());
    EXPECT_EQ(p->get_movement_steps(), 2);
    EXPECT_EQ(p->get_sword_damage(), 2);
    EXPECT_EQ(p->get_x(), 4);

    p->toggle_walking();
    world.move_player(1, Direction::LEFT);

    EXPECT_TRUE(p->is_walking());
    EXPECT_EQ(p->get_movement_steps(), 1);
    EXPECT_EQ(p->get_sword_damage(), 2);
    EXPECT_EQ(p->get_x(), 3);
}

TEST(WorldTest, CompletarSetCentroComunitarioAplicaRecompensa) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));

    EXPECT_FALSE(world.is_set_completed("dinero"));
    EXPECT_TRUE(world.complete_set("dinero"));
    EXPECT_TRUE(world.is_set_completed("dinero"));
    EXPECT_TRUE(world.is_market_discount_active());
    EXPECT_TRUE(world.is_double_sell_active());
}

TEST(WorldTest, SetDineroSeCompletaAlDonarDiezMilOro) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));

    Player& player = world.get_player(1);
    player.set_gold(12000);

    EXPECT_TRUE(world.donate_to_community_center(
            1, "dinero", ItemID::GOLD_ORB, 6000));
    EXPECT_EQ(player.get_gold(), 6000u);
    EXPECT_FALSE(world.is_set_completed("dinero"));

    EXPECT_TRUE(world.donate_to_community_center(
            1, "dinero", ItemID::GOLD_ORB, 4000));
    EXPECT_EQ(player.get_gold(), 2000u);
    EXPECT_TRUE(world.is_set_completed("dinero"));

    EXPECT_EQ(world.get_community_center().get_gold_donated(), 10000u);
}

TEST(WorldTest, SetMineralesRequiereLasCantidadesIndicadas) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));
    Player& player = world.get_player(1);

    player.pick_up_item(std::make_unique<Product>(ItemID::COAL_ORB, 10, Quality::BASE));
    player.pick_up_item(std::make_unique<Product>(ItemID::COAL_ORB, 10, Quality::BASE));

    EXPECT_TRUE(world.donate_to_community_center(
            1, "minerales", ItemID::COAL_ORB, 2));
    EXPECT_FALSE(world.is_set_completed("minerales"));
    EXPECT_EQ(player.get_inventory().get_amount(8), 0u);
}

TEST(WorldTest, DonacionIncompatibleNoConsumeElInventario) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));
    Player& player = world.get_player(1);

    player.pick_up_item(std::make_unique<Product>(ItemID::COAL_ORB, 10, Quality::BASE));

    EXPECT_FALSE(world.donate_to_community_center(
            1, "cultivos", ItemID::COAL_ORB, 1));
    EXPECT_FALSE(player.get_inventory().is_slot_empty(0));
}

TEST(WorldTest, CompletarTodosLosSetsProduceVictoria) {
    World world(5, 5);

    EXPECT_TRUE(world.complete_all_sets());
    EXPECT_TRUE(world.is_community_center_completed());
    EXPECT_TRUE(world.take_victory());
    EXPECT_FALSE(world.take_victory());
}

TEST(WorldTest, JugadorNoPuedeSalirDelMapa) {
    World world(5, 5);
    
    auto player = std::make_unique<Player>(1, 0, 0);
    Player* p = player.get();
    world.add_player(1, std::move(player));

    // 1. Intenta salirse por ARRIBA (y=0 -> restarle 1 causaría underflow)
    world.move_player(1, Direction::UP);

    EXPECT_EQ(p->get_x(), 0);
    EXPECT_EQ(p->get_y(), 0);
    EXPECT_EQ(p->get_facing(), Direction::UP);

    // 2. Intenta salirse por la IZQUIERDA (x=0 -> restarle 1 causaría underflow)
    world.move_player(1, Direction::LEFT);

    // Se queda en (0, 0) pero mira a la izquierda
    EXPECT_EQ(p->get_x(), 0);
    EXPECT_EQ(p->get_y(), 0);
    EXPECT_EQ(p->get_facing(), Direction::LEFT);
    
    // 3. Intenta salirse por la DERECHA desde el otro extremo
    p->set_position(4, 4); 
    world.move_player(1, Direction::RIGHT);
    
    EXPECT_EQ(p->get_x(), 4);
    EXPECT_EQ(p->get_y(), 4);
    EXPECT_EQ(p->get_facing(), Direction::RIGHT);
}

// ---------------------------------------------------------
// TEST 3: Colisión contra otras entidades físicas
// ---------------------------------------------------------
TEST(WorldTest, JugadorChocaContraEntidadSolida) {
    World world(5, 5);
    
    auto player = std::make_unique<Player>(1, 2, 2);
    Player* p = player.get();
    world.add_player(1, std::move(player));

    // Colocamos una pared sólida en (3, 2), justo a la derecha del jugador
    world.set_entity_at(3, 2, std::make_unique<ParedSolida>(3, 2));

    // Intentamos caminar hacia la pared
    world.move_player(1, Direction::RIGHT);

    // ¡Colisión! El jugador NO avanza, pero sí gira hacia la pared
    EXPECT_EQ(p->get_x(), 2);
    EXPECT_EQ(p->get_y(), 2);
    EXPECT_EQ(p->get_facing(), Direction::RIGHT);
}

// ---------------------------------------------------------
// TEST 4: agotar la energía desmaya, no mata
// ---------------------------------------------------------
TEST(WorldTest, GastarTodaLaEnergiaDesmayaSinBajarLaVida) {
    World world(5, 5);
    world.add_player(1, std::make_unique<Player>(1, 1, 1));

    // PICKAXE en el slot 0 contra una celda vacía: cada uso gasta 1 de
    // energía. Con 100 de energía hacen falta 100 usos.
    for (int i = 0; i < 200 && !world.get_player(1).faintedByEnergy(); ++i) {
        world.use_tool(1);
    }

    EXPECT_TRUE(world.get_player(1).faintedByEnergy());
    EXPECT_EQ(world.get_player(1).get_health(), 100u);
}

// ---------------------------------------------------------
// TEST 5: el Take con otro jugador cerca pide el regalo
// ---------------------------------------------------------
TEST(WorldTest, TakeJugadorCercanoPideRegalo) {
    World world(5, 5);
    auto giver = std::make_unique<Player>(1, 2, 2);
    Player* p = giver.get();
    world.add_player(1, std::move(giver));
    give_starter_seeds(world.get_player(1));
    world.add_player(2, std::make_unique<Player>(2, 3, 2));
    give_starter_seeds(world.get_player(2));

    // El Take manda el casillero elegido (la selección es local): con el
    // pico del slot 0 no se puede regalar, no se pide nada.
    commands::apply(world, 1, protocol::TakeMessage{Direction::RIGHT, 0});
    EXPECT_TRUE(world.take_gift_requests().empty());

    // Con una frutilla en ese casillero sí: queda el pedido para el otro
    // jugador, que es a quien Match manda el ServerGiftRequest.
    p->pick_up_item(std::make_unique<Product>(ItemID::STRAWBERRY, 80, Quality::BASE));
    commands::apply(world, 1, protocol::TakeMessage{Direction::RIGHT, 8});

    const auto offers = world.take_gift_requests();
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(offers[0].sender_id, 1);
    EXPECT_EQ(offers[0].receiver_id, 2);
    EXPECT_EQ(offers[0].item, ItemID::STRAWBERRY);
}

// ---------------------------------------------------------
// TEST 6: el receptor contesta y el emisor recibe el aviso
// ---------------------------------------------------------
TEST(WorldTest, ContestarElRegaloAvisaAlEmisor) {
    World world(5, 5);
    auto giver = std::make_unique<Player>(1, 2, 2);
    Player* p = giver.get();
    world.add_player(1, std::move(giver));
    give_starter_seeds(world.get_player(1));
    world.add_player(2, std::make_unique<Player>(2, 3, 2));
    give_starter_seeds(world.get_player(2));

    p->pick_up_item(std::make_unique<Product>(ItemID::STRAWBERRY, 80, Quality::BASE));
    commands::apply(world, 1, protocol::TakeMessage{Direction::RIGHT, 8});
    ASSERT_EQ(world.take_gift_requests().size(), 1u);

    // Acepta: se transfiere el ítem y queda el aviso para el emisor
    // (Match lo manda como ServerGiftAnswered y cierra su popup).
    commands::apply(world, 2, protocol::GiftResponseMessage{1, true});
    EXPECT_TRUE(p->get_inventory().is_slot_empty(8));
    auto answers = world.take_gift_answers();
    ASSERT_EQ(answers.size(), 1u);
    EXPECT_EQ(answers[0], 1);

    // Rechaza: no se transfiere nada, pero el aviso sale igual.
    commands::apply(world, 2, protocol::GiftResponseMessage{1, false});
    answers = world.take_gift_answers();
    ASSERT_EQ(answers.size(), 1u);
    EXPECT_EQ(answers[0], 1);
}

TEST(WorldTest, MundoAdCargaEscenasYTransfierePorPortal) {
    const worldmodel::WorldRepository repo(TALLER_WORLDS_DIR);
    const worldmodel::World wm = repo.load("ad");
    ASSERT_TRUE(worldmodel::WorldValidator().validate(wm).empty());

    World world(wm);
    // El mundo real tiene 18 mapas; la granja y el pueblo son obligatorios.
    EXPECT_TRUE(world.get_scene("farm").get_width() > 0);
    EXPECT_TRUE(world.get_scene("town").get_height() > 0);

    // La colision viene del TOML (una celda caminable donde hay portal).
    // Portal farm->town en (13,4) (size 2x1): pisarlo transfiere.
    auto player = std::make_unique<Player>(1, 13, 4, "farm");
    Player* p = player.get();
    world.add_player(1, std::move(player));
    world.set_active_scene("farm");

    // Disparar la interaccion de portal pisando la celda.
    world.move_player(1, Direction::RIGHT);
    // El jugador queda en town (o al menos cambio de escena).
    EXPECT_EQ(p->get_scene(), std::string("town"));
}
TEST(WorldTest, CabinCountYBedEnMundoAd) {
    const worldmodel::WorldRepository repo(TALLER_WORLDS_DIR);
    const worldmodel::World wm = repo.load("ad");
    World world(wm);
    EXPECT_EQ(world.cabin_count(), 1u);
    auto bed = world.cabin_bed(1);
    EXPECT_EQ(bed.first, std::string("cabin_1"));
    // cabaña 0 cae al spawn
    auto fallback = world.cabin_bed(0);
    EXPECT_EQ(fallback.first, world.spawn_map());
}

TEST(WorldTest, TodosLosMundosDelRepoSonValidos) {
    const worldmodel::WorldRepository repo(TALLER_WORLDS_DIR);
    for (const std::string& name : repo.listWorlds()) {
        const worldmodel::World wm = repo.load(name);
        const std::vector<worldmodel::ValidationIssue> issues =
                worldmodel::WorldValidator().validate(wm);
        EXPECT_TRUE(issues.empty()) << name;
    }
}







