cmake_minimum_required(VERSION 3.20)
project(AnnihilationProtocol VERSION 0.5.2 LANGUAGES C CXX)
set(AP_RELEASE_VERSION "0.5.2")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
option(AP_PORTABLE_RELEASE "Build a self-contained Windows x64 release" OFF)
if(AP_PORTABLE_RELEASE)
    if(NOT WIN32 OR NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "Portable releases require a 64-bit Windows MinGW kit.")
    endif()
    if(NOT CMAKE_GENERATOR STREQUAL "MinGW Makefiles" OR NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR "Use packaging/build_release.cmd to configure the portable Release build.")
    endif()
    # Do not accidentally link an installed shared raylib from the development PC.
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static libraries for the portable release" FORCE)
else()
    find_package(raylib 5.5 QUIET)
endif()
if(NOT TARGET raylib)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(AnnihilationProtocol
    src/application/game_application.cpp
    src/application/game_application.hpp
    src/common/math.hpp
    src/main.cpp
    src/entities/entity_id.hpp
    src/entities/entity_registry.hpp
    src/economy/resource_stockpile.hpp
    src/players/deployment.hpp
    src/ui/deployment_menu.hpp
    src/world/structures.cpp
    src/world/structure_specs.hpp
    src/network/tcp.hpp
    src/network/tcp.cpp
    src/network/lan.hpp
    src/network/lan.cpp
    src/ui/lan_lobby.hpp
    src/ui/lan_lobby.cpp
    src/world/deployment.cpp
    src/world/repair.cpp
    src/players/player_state.hpp
    src/players/player_roster.hpp
    src/engine/game_events.hpp
    src/engine/fixed_step.hpp
    src/resources/texture_cache.hpp
    src/resources/audio_cache.hpp
    src/resources/spatial_audio.hpp
    src/resources/spatial_audio.cpp
    src/resources/soundtrack.hpp
    src/resources/soundtrack.cpp
    src/resources/battlefield_loops.hpp
    src/resources/battlefield_loops.cpp
    src/resources/command_radio.hpp
    src/resources/command_radio.cpp
    src/ui/loading_screen.hpp
    src/resources/weapon_audio.hpp
    src/rendering/render_queue.hpp
    src/rendering/effect_cover.hpp
    src/rendering/animation.hpp
    src/rendering/particles.hpp
    src/rendering/debug_draw.hpp
    src/rendering/debug_draw.cpp
    src/physics/sprite_mask.hpp
    src/physics/mask_catalog.hpp
    src/physics/collision.hpp
    src/physics/spatial_grid.hpp
    src/infantry/infantry_classes.hpp
    src/map/map_catalog.hpp
    src/map/asset_categories.hpp
    src/editor/editor_creator.cpp
    src/editor/editor_palette.cpp
    src/editor/editor_view.cpp
    src/editor/editor_history.cpp
    src/editor/editor_browser.cpp
    src/editor/editor_objects.cpp
    src/editor/editor_preview.cpp
    src/editor/editor_properties.cpp
    src/map/map_data.cpp
    src/map/prefab.cpp
    src/map/map_data.hpp
    src/map/map_file.cpp
    src/map/map_file.hpp
    src/map/match_map_selection.hpp
    src/map/map_paths.hpp
    src/map/bundled_maps.hpp
    src/editor/map_editor.cpp
    src/editor/map_editor.hpp
    src/editor/tile_stroke.hpp
    src/rendering/game_assets.cpp
    src/rendering/game_assets.hpp
    src/rendering/tank_renderer.cpp
    src/rendering/tank_renderer.hpp
    src/rendering/world_renderer.cpp
    src/rendering/world_renderer.hpp
    src/tanks/heavy_tank.cpp
    src/tanks/heavy_tank.hpp
    src/tanks/medium_tank.cpp
    src/tanks/medium_tank.hpp
    src/tanks/tank.cpp
    src/tanks/tank.hpp
    src/tanks/turret_layout.hpp
    src/world/mammoth_crew.cpp
    src/tanks/team_color.hpp
    src/ui/menus.cpp
    src/ui/menus.hpp
    src/ui/game_hud.cpp
    src/ui/game_hud.hpp
    src/ui/crosshair.hpp
    src/ui/game_layout.hpp
    src/settings/keyboard_layout.hpp
    src/settings/keyboard_layout.cpp
    src/settings/game_settings.hpp
    src/settings/game_settings.cpp
    src/ui/tactical_intel.hpp
    src/rendering/fog_overlay.hpp
    src/ui/scroll_region.hpp
    src/ui/tactical_map.hpp
    src/ui/tactical_map.cpp
    src/ui/ui_theme.hpp
    src/ui/ui_text.hpp
    src/ui/ui_skin.hpp
    src/ui/ui_skin.cpp
    src/weapons/weapon_balance.hpp
    src/weapons/projectile.hpp
    src/weapons/ammunition.hpp
    src/weapons/microwave_heat.hpp
    src/tanks/light_tank.cpp
    src/tanks/light_tank.hpp
    src/tanks/flamethrower_tank.cpp
    src/tanks/flamethrower_tank.hpp
    src/tanks/microwave_tank.cpp
    src/tanks/microwave_tank.hpp
    src/tanks/mammoth_tank.cpp
    src/tanks/mammoth_tank.hpp
    src/world/combat_units.hpp
    src/world/combat_balance.hpp
    src/world/ai_navigation.cpp
    src/world/ai_team.cpp
    src/world/commander_ai.cpp
    src/world/commander_ai.hpp
    src/world/vision.hpp
    src/world/combat_units.cpp
    src/world/area_beams.cpp
    src/world/player_interaction.cpp
    src/rendering/combat_unit_renderer.cpp
    src/rendering/projectile_renderer.cpp
    src/rendering/engineer_effects.hpp
    src/rendering/combat_effects.hpp
    src/rendering/flame_renderer.hpp
    src/rendering/microwave_renderer.hpp
    src/rendering/projectile_renderer.hpp
    src/world/object_damage.cpp
    src/world/world.cpp
    src/world/world.hpp
)
target_include_directories(AnnihilationProtocol PRIVATE
    src/application src/common src/rendering src/tanks src/ui src/weapons src/world src/map src/editor src/entities src/players src/engine src/physics src/infantry src/resources src/settings src/economy src/network
)
find_package(Threads REQUIRED)
target_link_libraries(AnnihilationProtocol PRIVATE raylib Threads::Threads)
if(WIN32)
    target_link_libraries(AnnihilationProtocol PRIVATE user32 ws2_32 iphlpapi)
endif()
if(AP_PORTABLE_RELEASE)
    # MinGW's C++ and thread runtimes must not be required on a tester's PC.
    # Windows system DLLs remain dynamically linked. Packaging verifies the PE imports.
    target_link_options(AnnihilationProtocol PRIVATE -static -static-libgcc -static-libstdc++)
    target_compile_definitions(AnnihilationProtocol PRIVATE AP_PORTABLE_RELEASE=1)
    if(NOT CMAKE_OBJDUMP OR NOT raylib_SOURCE_DIR)
        message(FATAL_ERROR "Portable packaging needs MinGW objdump and the fetched raylib source.")
    endif()
    configure_file(packaging/package_portable.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/package_portable.cmake" @ONLY)
else()
    target_compile_definitions(AnnihilationProtocol PRIVATE
        ANNIHILATION_PROTOCOL_MAPS="${CMAKE_CURRENT_SOURCE_DIR}/maps"
        ANNIHILATION_PROTOCOL_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()
add_custom_command(TARGET AnnihilationProtocol POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:AnnihilationProtocol>/assets"
)


