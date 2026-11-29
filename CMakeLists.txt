cmake_minimum_required(VERSION 3.24)

if (NOT DEFINED CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER g++)
endif()

# c89-gcc fuerza -std=c89 y rechaza cualquier otro -std; SDL2 necesita C99+.
if (CMAKE_C_COMPILER MATCHES "c89" OR "$ENV{CC}" MATCHES "c89")
    set(CMAKE_C_COMPILER gcc CACHE FILEPATH "" FORCE)
endif()

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS ON)

project(taller_tp
    VERSION 1.0
    HOMEPAGE_URL "https://github.com/CandelaRiveroA/tp-grupal-grupo-7"
    LANGUAGES CXX
    )

# Genera compile_commands.json en el build dir: lo usan IntelliSense de
# VS Code (cpptools) y clangd para resolver los include paths reales.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Export compile commands for IntelliSense/clangd")

option(TALLER_TESTS "Enable / disable tests." ON)
option(TALLER_CLIENT "Enable / disable client program." ON)
option(TALLER_SERVER "Enable / disable server program." ON)
option(TALLER_EDITOR "Enable / disable editor program." ON)
# Herramienta PROVISORIA para inspeccionar celdas de una hoja de sprites
# (ver client/sdl/dev/tile_inspector_main.cpp). OFF por defecto: no afecta
# el build normal del cliente/servidor/editor. Encenderla con
# -DTALLER_TILE_INSPECTOR=ON compila el ejecutable taller_tile_inspector.
option(TALLER_TILE_INSPECTOR "Enable / disable provisional tile inspector." OFF)
# -DTALLER_QT_HARNESS=ON compila los harness de UI de Qt (offscreen).
option(TALLER_QT_HARNESS "Enable / disable the Qt UI harnesses (offscreen)." OFF)
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." ON)

set(TALLER_ASSETS_DIR "${CMAKE_SOURCE_DIR}/client/sdl/assets")

message(CMAKE_CXX_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}")

# Define target: lib common between client, server and editor programs
# HEY TODO XXX: change the name to something that you like
add_library(taller_common STATIC)

# add the source files that make the lib
# HEY!! TODO XXX: add more subfolders here
add_subdirectory(common/)


# set compiler warnings to the targets
include(cmake/CompilerWarnings.cmake)
set_project_warnings(taller_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

# Say where the headers will be found required by library target
# Make this PUBLIC so any dependant linking lib will inherit this
# location (so our dependants will not have to explicitly request this)
# "." permite "#include \"common/foo.h\""; "common" permite el estilo corto
# "#include \"common_foo.h\"" que usan client/ y server/.
target_include_directories(taller_common PUBLIC . common)

# HEY!! TODO XXX: you need to install some runtime and dev libraries *before*
# compiling the client/editor code.
#
# In xubuntu 24.04 these are:
#
# sudo apt-get install libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth libwavpack1 libwavpack-dev libfreetype-dev wavpack
#

# Install libSDL2 and libSDL2pp (for client or editor)
# HEY!! TODO XXX: add more dependendies (either for client, server or editor)
if(TALLER_CLIENT OR TALLER_TILE_INSPECTOR)
    include(FetchContent)

    # libsdl2pp, al traerse vía FetchContent, no declara sus propias
    # options (solo lo hace cuando es el proyecto raíz): el padre tiene
    # que setearlas. SDL2PP_WITH_IMAGE habilita los constructores
    # Texture(renderer, path) / Surface(path) para cargar sprites desde
    # un archivo (PNG) sin recortar nada por frame en disco.
    # SDL2PP_WITH_TTF habilita SDL2pp::Font (texto con fuente .ttf,
    # sdl::TextRenderer).
    set(SDL2PP_WITH_IMAGE ON)
    set(SDL2PP_WITH_TTF ON)

    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.30.8
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-2.8.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-2.8.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.22.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        libSDL2pp
        OVERRIDE_FIND_PACKAGE
        URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
endif()

# toml++: parser TOML header-only (C++17). Se usa para describir los
# escenarios como datos (ver client/world/scenes.toml) y cargarlos sin
# recompilar. Se trae con FetchContent igual que SDL2/GoogleTest; tag
# pinned (no rango abierto) para builds reproducibles. Lo necesitan el
# cliente (lo dibuja) y los tests (prueban el loader), así que se trae
# siempre que alguno de los dos esté habilitado.
if(TALLER_CLIENT OR TALLER_EDITOR OR TALLER_TESTS OR TALLER_QT_HARNESS)
    include(FetchContent)
    FetchContent_Declare(
        tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(tomlplusplus)

    add_library(taller_toml STATIC common/toml/TomlDocument.cpp)
    set_project_warnings(taller_toml ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_include_directories(taller_toml PUBLIC ${CMAKE_SOURCE_DIR}/common)
    target_link_libraries(taller_toml PUBLIC tomlplusplus::tomlplusplus)

    add_library(taller_world_model STATIC)
    add_subdirectory(common/world_model)
    set_project_warnings(taller_world_model ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_include_directories(taller_world_model PUBLIC ${CMAKE_SOURCE_DIR}/common)
    target_link_libraries(taller_world_model PUBLIC taller_toml)
endif()

# utf8cpp: helpers UTF-8 header-only (backspace y tope del paste del
# chat). Mismo criterio de tag pinned que toml++.
if(TALLER_CLIENT OR TALLER_TESTS OR TALLER_QT_HARNESS)
    include(FetchContent)
    FetchContent_Declare(
        utf8cpp
        GIT_REPOSITORY https://github.com/nemtrif/utfcpp.git
        GIT_TAG v4.2.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(utf8cpp)
endif()

# Librería del cliente SIN dependencia de SDL: datos puros de la escena,
# el loader de TOML, el logger de la sección SDL (que solo escribe a
# stderr, no usa SDL), el FrameClock del game loop (cálculo puro de
# std::chrono, sin SDL ni sleeps), la geometría de TileLayout/ElementLayout,
# el Viewport y los índices espaciales (solo aritmética; el blit vive en
# ElementPainter). Al no depender de SDL, los tests la
# pueden linkear y probar esta lógica sin levantar una ventana. El
# cliente también la linkea. Se crea acá (raíz) porque la necesitan
# client y tests.
if(TALLER_CLIENT OR TALLER_TESTS OR TALLER_QT_HARNESS)
    add_library(taller_client_world STATIC
        client/world/ConfigError.cpp
        client/world/AmbienceCatalog.cpp
        client/world/AmbienceConfigLoader.cpp
        client/world/HourWindow.cpp
        client/world/MapIdSet.cpp
        client/world/MapIdSetReader.cpp
        client/world/MapIdSetLoader.cpp
        client/game/NightLight.cpp
        client/world/ObtainedSoundCatalog.cpp
        client/world/ObtainedSoundConfigLoader.cpp
        client/game/AmbienceDirector.cpp
        client/world/SceneConfigLoader.cpp
        client/world/SceneTomlReader.cpp
        client/world/SceneSwitcher.cpp
        client/world/ScenesRoomSource.cpp
        client/world/WorldMapLoader.cpp
        client/world/MapSceneAdapter.cpp
        client/world/ArtCellFit.cpp
        client/world/MapLayerAdapter.cpp
        client/world/MapObjectAdapter.cpp
        client/world/MapAnchorAdapter.cpp
        client/world/EditorWorldSource.cpp
        client/world/SceneSources.cpp
        client/world/TileLayerLayout.cpp
        client/world/OverlayTomlReader.cpp
        client/world/OverlayLoader.cpp
        client/world/OverlayAudit.cpp
        client/world/DepthOrder.cpp
        client/world/FurnitureLayout.cpp
        client/world/FurnitureFootprint.cpp
        client/world/FurnitureGeometry.cpp
        client/world/FurnitureViews.cpp
        client/world/SceneDescription.cpp
        client/world/CharacterCatalog.cpp
        client/world/CharacterCatalogLoader.cpp
        client/world/CharacterPaletteLoader.cpp
        client/world/CreatureCatalog.cpp
        client/world/CharacterTomlReader.cpp
        client/world/ActionNames.cpp
        client/world/ContentIds.cpp
        client/world/CharacterLayout.cpp
        client/world/InventoryTomlReader.cpp
        client/world/InventoryConfigLoader.cpp
        client/world/InventoryLayout.cpp
        client/world/NpcCatalog.cpp
        client/world/NpcVisuals.cpp
        client/world/NpcPopupLayout.cpp
        client/world/MarketCatalog.cpp
        client/world/CommunityCatalog.cpp
        client/world/CommunityPopupStyle.cpp
        client/world/QualitySlotRow.cpp
        client/world/MarketPaging.cpp
        client/world/MarketPopupLayout.cpp
        client/world/MarketSideNames.cpp
        client/world/CropQualityNames.cpp
        client/world/MarketOfferResolver.cpp
        client/world/ContentCatalog.cpp
        client/world/CursorCatalog.cpp
        client/world/CursorConfigLoader.cpp
        client/world/CursorTomlReader.cpp
        client/world/DialogCatalog.cpp
        client/world/DialogConfigLoader.cpp
        client/world/DialogTomlReader.cpp
        client/world/DialogLayout.cpp
        client/world/DroppedItemLayout.cpp
        client/world/SpriteVisual.cpp
        client/world/DigitCatalog.cpp
        client/world/DigitConfigLoader.cpp
        client/world/DigitTomlReader.cpp
        client/world/ToolOverlay.cpp
        client/world/ToolOverlayLayout.cpp
        client/world/ToolOverlayLoader.cpp
        client/world/ToolOverlayTomlReader.cpp
        client/world/ResourceCatalog.cpp
        client/world/ResourceConfigLoader.cpp
        client/world/ResourceTomlReader.cpp
        client/world/ObtainedBannerCatalog.cpp
        client/world/ObtainedBannerConfigLoader.cpp
        client/world/ObtainedBannerTomlReader.cpp
        client/world/ObtainedBannerLayout.cpp
        client/world/AnchorLayout.cpp
        client/world/HudOverlayCatalog.cpp
        client/world/HudOverlayTomlReader.cpp

        # Chatbox: layout como datos y geometría de las cajas.
        client/world/ChatTomlReader.cpp
        client/world/ChatConfigLoader.cpp
        client/world/ChatLayout.cpp
        client/world/ChatPanel.cpp

        client/world/HudFillLayout.cpp
        client/world/HudSlotLayout.cpp
        client/world/HudOverlayConfigLoader.cpp
        client/world/ScenePixelMapper.cpp
        client/world/ElementLayout.cpp
        client/world/ChunkGrid.cpp
        client/world/SceneElementIndex.cpp
        client/world/EntityAppearance.cpp
        client/game/ViewSpatialIndex.cpp
        client/game/FootstepCue.cpp
        client/game/ResourceAudioCue.cpp
        client/game/ValueChangeCue.cpp
        client/game/ObtainedBannerQueue.cpp
        client/game/LocalWorldView.cpp
        client/game/GameClient.cpp
        client/game/FloorItems.cpp
        client/game/InteractionSession.cpp
        client/game/ObjectPicker.cpp
        client/game/DialogAnimator.cpp
        client/game/SoundCue.cpp
        client/game/AmbientSoundScheduler.cpp
        client/game/MoveCommand.cpp
        client/game/PlayerController.cpp
        client/game/ViewMotion.cpp
        client/game/WalkPacer.cpp
        client/game/ActionResolver.cpp
        client/game/NpcPlacementResolver.cpp
        client/game/MarketPopupState.cpp
        client/game/CommunityBoardResolver.cpp
        client/game/CommunityPopupState.cpp
        client/game/PagedModalState.cpp
        client/game/PropAnimator.cpp
        client/game/FurnitureKey.cpp
        client/game/SlotStacker.cpp
        client/game/ContainerSession.cpp
        client/game/InventorySelector.cpp
        # SDL: cultivos, terreno, build-place y contenido en las manos.
        client/world/ContentTraits.cpp
        client/world/CropCatalog.cpp
        client/world/CropTomlReader.cpp
        client/world/CropConfigLoader.cpp
        client/world/GroundCatalog.cpp
        client/world/GroundTomlReader.cpp
        client/world/GroundConfigLoader.cpp
        client/world/CellPatch.cpp
        client/world/BuildPlaceCatalog.cpp
        client/world/BuildPlaceTomlReader.cpp
        client/world/BuildPlaceConfigLoader.cpp
        client/world/BuildPlaceLayout.cpp
        client/world/HeldItemLayout.cpp
        client/world/Grid.cpp
        client/world/FarmCatalogs.cpp
        client/game/CropSystem.cpp
        client/game/FarmSelection.cpp
        client/game/EnterSelection.cpp
        client/game/AreaProximity.cpp
        client/game/StructureSelection.cpp
        client/game/PopupState.cpp
        client/game/GiftThanks.cpp
        client/game/WorldMapState.cpp
        client/game/SceneTransition.cpp
        client/game/SceneSnapshot.cpp
        client/game/DayPhase.cpp
        client/game/FractionStat.cpp
        client/world/FontCatalog.cpp
        client/world/NoticeLayout.cpp
        client/world/NameplateLayout.cpp
        client/game/NoticeQueue.cpp
        client/world/PromptLayout.cpp
        client/world/SettingsLayout.cpp
        client/world/SliderLayout.cpp
        client/game/SettingsState.cpp
        client/world/WorldMapConfig.cpp
        client/world/WorldMapLayout.cpp
        client/world/VictoryLayout.cpp
        client/game/VictoryPopupState.cpp
        client/world/PagedModal.cpp
        client/world/PixelBox.cpp
        client/world/NineSliceBoxes.cpp
        client/world/WireDirections.cpp
        client/world/TomlConfigReader.cpp
        client/world/CreatureKindNames.cpp
        client/game/ToolUseCue.cpp
        client/game/ActionStartCue.cpp
        client/core/ToolUseSounds.cpp
        client/core/ObtainedSounds.cpp
        client/core/SessionSounds.cpp
        client/core/ActionSounds.cpp
        client/game/CarrySelection.cpp
        client/game/PlantingSelection.cpp
        client/game/PlacementSelection.cpp
        client/game/FurnitureOrientation.cpp
        client/core/StartupSequence.cpp
        client/sdl/log/Logger.cpp
        client/sdl/loop/FrameClock.cpp
        client/sdl/render/Camera.cpp
        client/sdl/render/CameraZoom.cpp
        client/sdl/render/Viewport.cpp
        client/sdl/render/TileLayout.cpp)
    target_include_directories(taller_client_world PUBLIC client)
    target_link_libraries(taller_client_world PUBLIC utf8cpp
                          taller_toml taller_world_model taller_common)
    set_project_warnings(taller_client_world ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
endif()

# Program section
# ---------------
if(TALLER_CLIENT OR TALLER_EDITOR OR TALLER_QT_HARNESS)
    set(QT_NO_STANDARD_PROJECT_SETUP ON)
    find_package(Qt6 COMPONENTS Widgets REQUIRED)

    # Piezas de Qt compartidas por cliente, editor y harness (cielo, 9-slice,
    # cursor, boton de sprite). El .qrc NO va aca: se lista en cada ejecutable
    # (un .qrc dentro de una .a se descarta en el link sin Q_INIT_RESOURCE).
    add_library(taller_qt_theme STATIC
        common/qt_theme/TitleBackdrop.cpp
        common/qt_theme/NineSlice.cpp
        common/qt_theme/GameCursor.cpp
        common/qt_theme/TitleButton.cpp
        common/qt_theme/TitleButton.h)   # Q_OBJECT: AUTOMOC lo necesita
    set_target_properties(taller_qt_theme PROPERTIES AUTOMOC ON)
    target_include_directories(taller_qt_theme PUBLIC ${CMAKE_SOURCE_DIR}/common)
    target_link_libraries(taller_qt_theme PUBLIC Qt6::Widgets)
    set_project_warnings(taller_qt_theme ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
endif()

if(TALLER_CLIENT)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_client)

    # Make them depend on taller_common lib
    add_dependencies(taller_client taller_common SDL2pp::SDL2pp SDL2_mixer)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(client)

    set_project_warnings(taller_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # add libSDL2pp's headers
    target_include_directories(taller_client PRIVATE ${libSDL2pp_SOURCE_DIR})

    # Link the taller_common lib target
    # (keyword form: required so client/ can link imported targets
    # like Qt6::Widgets from its own directory scope)
    target_link_libraries(taller_client PRIVATE taller_common SDL2pp::SDL2pp
                          SDL2_mixer::SDL2_mixer taller_client_world)

    add_custom_target(client_assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/client/sdl/assets
                ${CMAKE_BINARY_DIR}/assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/common/qt_theme/resources/fonts
                ${CMAKE_BINARY_DIR}/assets/fonts
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/assets/taller_client_icon.png
                ${CMAKE_BINARY_DIR}/assets/taller_client_icon.png
        COMMENT "Copiando assets del cliente al directorio del build")

    add_custom_target(client_sounds ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/client/sdl/sounds
                ${CMAKE_BINARY_DIR}/sounds
        COMMENT "Copiando sonidos del cliente al directorio del build")

    # Target de copia, no POST_BUILD: el POST_BUILD anterior solo corría
    # si el binario relinkeaba, y editar un TOML o sumar un .ogg dejaba
    # la copia stale. Un target ALL corre en TODA build, cambie el
    # código o no. (El cliente busca por TALLER_ASSET_DIR /
    # TALLER_SOUNDS_DIR, definidos en client/CMakeLists.txt.)
    add_dependencies(taller_client client_assets client_sounds)
endif()

# ------------------------------------------------------------
# Herramienta PROVISORIA: inspector de celdas de una hoja de sprites.
# Ejecutable aparte (no toca taller_client): su propio main() abre la
# ventana directo, sin lobby ni intro. Reusa SOLO las fuentes SDL que
# necesita (contexto, spritesheet, config de ventana) y nada de Qt.
# Borrar este bloque y client/sdl/dev/ lo elimina del proyecto.
# ------------------------------------------------------------
if(TALLER_QT_HARNESS)
    add_subdirectory(client/qt/harness)
endif()

if(TALLER_TILE_INSPECTOR)
    add_executable(taller_tile_inspector
        client/sdl/dev/tile_inspector_main.cpp
        client/core/Constants.cpp
        client/core/WindowConfig.cpp
        client/sdl/context/SdlContext.cpp
        client/sdl/render/SpriteSheet.cpp)

    add_dependencies(taller_tile_inspector taller_common SDL2pp::SDL2pp)

    set_project_warnings(taller_tile_inspector
                         ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # Headers del cliente ("core/...", "sdl/...") y de libSDL2pp.
    target_include_directories(taller_tile_inspector PRIVATE
        ${CMAKE_SOURCE_DIR}/client
        ${libSDL2pp_SOURCE_DIR})

    target_link_libraries(taller_tile_inspector PRIVATE
        taller_common SDL2pp::SDL2pp)

    # Mismo mecanismo de assets que el cliente: el inspector busca la
    # hoja por TALLER_ASSET_DIR y los assets se copian junto al binario.
    target_compile_definitions(taller_tile_inspector PRIVATE
        TALLER_ASSET_DIR=\"${CMAKE_BINARY_DIR}/assets\")

    if(TARGET client_assets)
        add_dependencies(taller_tile_inspector client_assets)
    else()
        add_custom_command(TARGET taller_tile_inspector POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_SOURCE_DIR}/client/sdl/assets
                    ${CMAKE_BINARY_DIR}/assets
            COMMENT "Copiando assets para el tile inspector")
    endif()

    # El inspector también abre hojas de Qt; se copian junto a los assets.
    add_custom_command(TARGET taller_tile_inspector POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/client/qt/resources
                ${CMAKE_BINARY_DIR}/assets/qt/resources
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/common/qt_theme/resources
                ${CMAKE_BINARY_DIR}/assets/qt/resources
        COMMENT "Copiando recursos Qt para el tile inspector")
endif()

if(TALLER_SERVER)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_server)

    # Make them depend on taller_common lib
    add_dependencies(taller_server taller_common)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(server)

    set_project_warnings(taller_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # Link the taller_common lib target
    target_link_libraries(taller_server taller_common taller_world_model)
endif()

if(TALLER_EDITOR)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_editor)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(editor)

    set_project_warnings(taller_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
endif()


# Testing section
# ---------------

if(TALLER_TESTS)
    # Let's use google test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    # (borrowed from https://google.github.io/googletest/quickstart-cmake.html)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    # target for testing
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_tests)

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    add_dependencies(taller_tests taller_common)

    # Say where to find the xoz headers
    # HEY!! TODO XXX: add more subfolders here
    target_include_directories(taller_tests PUBLIC .)

    # Add the source files to the taller_tests target
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(tests/)

    # Set the compiler warnings to the tests target (but be a little lesser strict)
    set_project_warnings(taller_tests ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)

    # Say where googletest headers can be found
    target_include_directories(taller_tests
        PUBLIC
        ${gtest_SOURCE_DIR}/include
        ${gmock_SOURCE_DIR}/include
        )

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    target_link_libraries(taller_tests
        taller_common
        taller_client_world
        taller_world_model
        GTest::gtest_main
    )

    # Ruta del scenes.toml real (en el árbol de fuentes) para el test de
    # integración del loader: así se verifica que el archivo que usa el
    # juego parsea y produce la escena esperada, sin copiarlo a mano.
    target_compile_definitions(taller_tests PRIVATE
        TALLER_SCENES_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/scenes.toml\"
        TALLER_EDITOR_SCENARIOS_DIR=\"${CMAKE_SOURCE_DIR}/editor/scenarios\"
        TALLER_OVERLAY_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/overlay.toml\"
        TALLER_NPCS_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/npcs.toml\"
        TALLER_CHARACTERS_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/characters.toml\"
        TALLER_INVENTORY_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/inventory.toml\"
        TALLER_CROPS_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/crops.toml\"
        TALLER_TOOLS_OVERLAY_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/tools_overlay.toml\"
        TALLER_SCENARIO_FIXTURES_DIR=\"${CMAKE_SOURCE_DIR}/tests/fixtures/scenarios\"
        TALLER_PREFABS_TOML=\"${CMAKE_SOURCE_DIR}/editor/prefabs.toml\"
        TALLER_DIALOGS_TOML=\"${CMAKE_SOURCE_DIR}/client/sdl/assets/ui/dialogs.toml\"
        TALLER_WORLDS_DIR=\"${CMAKE_SOURCE_DIR}/worlds\")
endif()
