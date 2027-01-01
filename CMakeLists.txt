cmake_minimum_required(VERSION 3.20)
project(AnnihilationProtocol VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
find_package(raylib 5.5 QUIET)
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
    src/resources/weapon_audio.hpp
    src/rendering/render_queue.hpp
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
    src/map/map_paths.hpp
    src/editor/map_editor.cpp
    src/editor/map_editor.hpp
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
    src/tanks/light_tank.cpp
    src/tanks/light_tank.hpp
    src/tanks/flamethrower_tank.cpp
    src/tanks/flamethrower_tank.hpp
    src/tanks/microwave_tank.cpp
    src/tanks/microwave_tank.hpp
    src/tanks/mammoth_tank.cpp
    src/tanks/mammoth_tank.hpp
    src/world/combat_units.hpp
    src/world/commander_ai.cpp
    src/world/commander_ai.hpp
    src/world/vision.hpp
    src/world/combat_units.cpp
    src/world/player_interaction.cpp
    src/rendering/combat_unit_renderer.cpp
    src/rendering/projectile_renderer.cpp
    src/rendering/projectile_renderer.hpp
    src/world/object_damage.cpp
    src/world/world.cpp
    src/world/world.hpp
)
target_include_directories(AnnihilationProtocol PRIVATE
    src/application src/common src/rendering src/tanks src/ui src/weapons src/world src/map src/editor src/entities src/players src/engine src/physics src/infantry src/resources src/settings src/economy src/network
)
target_link_libraries(AnnihilationProtocol PRIVATE raylib)
if(WIN32)
    target_link_libraries(AnnihilationProtocol PRIVATE user32 ws2_32 iphlpapi)
endif()
target_compile_definitions(AnnihilationProtocol PRIVATE ANNIHILATION_PROTOCOL_MAPS="${CMAKE_CURRENT_SOURCE_DIR}/maps" ANNIHILATION_PROTOCOL_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/assets")
add_custom_command(TARGET AnnihilationProtocol POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:AnnihilationProtocol>/assets"
)

