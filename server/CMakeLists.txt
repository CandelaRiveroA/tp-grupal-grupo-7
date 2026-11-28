target_sources(taller_server
    PRIVATE
    # .cpp files
    main.cpp
    server.cpp
    acceptor.cpp
    client_handler.cpp
    matches_monitor.cpp
    server_sender.cpp
    server_receiver.cpp
    match.cpp
    world_view.cpp
    commands/move_command.cpp
    commands/pick_command.cpp
    commands/take_command.cpp
    commands/sleep_command.cpp
    commands/chat_command.cpp
    commands/cmd/item_commands.cpp
    commands/cmd/player_commands.cpp
    commands/cmd/community_commands.cpp
    commands/cmd/merchant_commands.cpp
    commands/gift_command.cpp
    server_output_monitor.cpp
    domain/map/cell.cpp
    domain/map/world.cpp
    domain/map/scene.cpp
    domain/map/farm.cpp
    domain/map/barn.cpp
    domain/map/town.cpp
    domain/map/dungeon_floor.cpp
    domain/map/portal.cpp
    domain/entities/i_entity.cpp
    domain/entities/i_movable.cpp
    domain/entities/entity_controller.cpp
    domain/entities/player.cpp
    domain/entities/dropped_item.cpp
    domain/enemies/enemy.cpp
    domain/enemies/skeleton.cpp
    domain/enemies/orc.cpp
    domain/enemies/vampire.cpp
    domain/enemies/vampiress.cpp
    domain/enemies/skull.cpp
    domain/enemies/enemy_controller.cpp
    domain/animals/animal.cpp
    domain/animals/animal_catalog.cpp
    domain/animals/chicken.cpp
    domain/animals/cow.cpp
    domain/furniture/furniture_catalog.cpp
    domain/furniture/furniture.cpp
    domain/furniture/bed.cpp
    domain/furniture/chest_entity.cpp
    domain/inventory/inventory.cpp
    domain/inventory/item.cpp
    domain/inventory/product.cpp
    domain/inventory/decoration_item.cpp
    domain/inventory/slot.cpp
    domain/inventory/tool.cpp
    domain/minerals/mineral.cpp
    domain/minerals/coal_rock.cpp
    domain/minerals/lapis_rock.cpp
    domain/minerals/silver_rock.cpp
    domain/minerals/gold_rock.cpp
    domain/minerals/rock.cpp
    domain/minerals/mine_controller.cpp
    domain/crops/crop.cpp
    domain/crops/strawberry.cpp
    domain/crops/green_onion.cpp
    domain/crops/potato.cpp
    domain/crops/pumpkin.cpp
    domain/community/community_center.cpp
    domain/community/community_set_catalog.cpp
    domain/community/community_set_rewards.cpp
    domain/npc/merchant.cpp
    domain/npc/robin.cpp
    domain/npc/marnie.cpp
    PUBLIC
    # .h files
    server.h
    acceptor.h
    client_handler.h
    matches_monitor.h
    server_sender.h
    server_receiver.h
    match.h
    world_view.h
    commands/commands.h
    server_output_monitor.h
    )

target_include_directories(taller_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(NOT DEFINED TALLER_INSTALL_WORLDS_DIR)
    set(TALLER_INSTALL_WORLDS_DIR "${CMAKE_SOURCE_DIR}/worlds")
endif()

target_compile_definitions(taller_server PRIVATE
    "TALLER_WORLDS_DIR=\"${TALLER_INSTALL_WORLDS_DIR}\""
)
