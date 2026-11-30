#include <cstddef>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"
#include "world/DepthOrder.h"
#include "world/SceneElementIndex.h"

namespace {

using world::Color;
using world::DrawMode;
using world::DrawSpec;
using world::ElementPlacement;
using world::GridCell;
using world::GridSpan;
using world::PixelRect;
using world::SceneDescription;
using world::SceneElementIndex;
using world::ScenePixelMapper;
using world::TileSetDef;

ElementPlacement tileElement(int column, int row) {
	return ElementPlacement{
		"tiles",
		GridSpan{1, 1},
		{{0, 0}},
		DrawSpec{DrawMode::Tile, 1, 1},
		GridCell{column, row},
		GridSpan{2, 2},
		std::nullopt,
	};
}

TEST(SceneElementIndexTest, QueryReturnsOnlyVisibleElementsInSceneOrder) {
	SceneDescription scene;
	scene.floorColor = Color{0, 0, 0, 255};
	scene.grid = GridSpan{100, 100};
	scene.cellPixelSize = 32;
	scene.tilesets["tiles"] = TileSetDef{"sheet.png", 16, 16};
	scene.elements.push_back(tileElement(0, 0));
	scene.elements.push_back(tileElement(50, 50));

	SceneElementIndex index;
	index.rebuild(scene, ScenePixelMapper{32});

	std::vector<std::uint32_t> visible;
	index.query(PixelRect{0, 0, 64, 64}, visible);

	ASSERT_EQ(visible.size(), 1u);
	EXPECT_EQ(visible[0], 0u);
}

TEST(SceneElementIndexTest, RebuildReplacesThePreviousIndex) {
	SceneDescription scene;
	scene.floorColor = Color{0, 0, 0, 255};
	scene.grid = GridSpan{100, 100};
	scene.cellPixelSize = 32;
	scene.tilesets["tiles"] = TileSetDef{"sheet.png", 16, 16};
	scene.elements.push_back(tileElement(50, 50));

	SceneElementIndex index;
	index.rebuild(scene, ScenePixelMapper{32});
	index.rebuild(scene, ScenePixelMapper{32});

	std::vector<std::uint32_t> visible;
	index.query(PixelRect{1600, 1600, 64, 64}, visible);

	ASSERT_EQ(visible.size(), 1u);
	EXPECT_EQ(visible[0], 0u);
}

TEST(DepthOrderTest, NpcsDrawAboveEntitiesBehindOrOnSameRowAndBelowThoseInFront) {
	world::DepthOrder order;
	order.addNpc(7, 0);
	order.addEntity(6, 0);  // detrás (cabeza del NPC)
	order.addEntity(7, 1);  // misma fila que los pies del NPC
	order.addEntity(8, 2);  // delante del NPC

	const std::vector<world::DepthItem>& items = order.sorted();
	ASSERT_EQ(items.size(), 4u);
	EXPECT_EQ(items[0].kind, world::DepthKind::Entity);
	EXPECT_EQ(items[0].index, 0u);
	EXPECT_EQ(items[1].kind, world::DepthKind::Entity);
	EXPECT_EQ(items[1].index, 1u);
	EXPECT_EQ(items[2].kind, world::DepthKind::Npc);
	EXPECT_EQ(items[2].index, 0u);
	EXPECT_EQ(items[3].kind, world::DepthKind::Entity);
	EXPECT_EQ(items[3].index, 2u);
}

// Sin elementos, muebles ni NPCs en la escena, las entidades igual tienen
// que ordenarse por fila: el jugador local se agrega primero y, si no se
// ordenara, los animales y enemigos se dibujarían siempre encima de él.
TEST(DepthOrderTest, EntitiesSortByRowWithoutElements) {
	world::DepthOrder order;
	order.addEntity(8, 0);  // jugador local
	order.addEntity(7, 1);  // animal arriba
	order.addEntity(9, 2);  // enemigo abajo

	const std::vector<world::DepthItem>& items = order.sorted();
	ASSERT_EQ(items.size(), 3u);
	EXPECT_EQ(items[0].index, 1u);
	EXPECT_EQ(items[1].index, 0u);
	EXPECT_EQ(items[2].index, 2u);
}

}  // namespace
