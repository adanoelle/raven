cmake_minimum_required(VERSION 3.25)

project(raven
    VERSION 0.1.0
    DESCRIPTION "Pixel art roguelike game"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output binaries to predictable locations
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Options
option(RAVEN_ENABLE_TESTS "Build tests" ON)
option(RAVEN_ENABLE_ASAN "Enable Address Sanitizer" OFF)
# The debug overlay is a development tool: default it off for optimised
# (shipping) configurations so F1 does nothing in a release build.
if(CMAKE_BUILD_TYPE MATCHES "^(Release|MinSizeRel)$")
    set(RAVEN_IMGUI_DEFAULT OFF)
else()
    set(RAVEN_IMGUI_DEFAULT ON)
endif()
option(RAVEN_ENABLE_IMGUI "Enable Dear ImGui debug overlay" ${RAVEN_IMGUI_DEFAULT})
option(RAVEN_ENABLE_STEAM "Enable Steamworks (needs SDK in vendor/steamworks/sdk)" OFF)
option(RAVEN_PLATFORM_CONSOLE "Fixed-display console target: hides window settings" OFF)
option(RAVEN_ENABLE_SHADER_LIGHTING "Prototype: light the world with a shader (ADR-0028)" OFF)
# What is used to work on the lighting, not to play with it: the check and
# the benchmark (--check-lighting, --bench-lighting), tables and mockups
# read again as their files change, and the RAVEN_START_ROOM, RAVEN_MOCKUP
# and RAVEN_LIGHTING_TABLES environment variables. Off for shipping
# configurations, as the debug overlay is. Needs RAVEN_ENABLE_SHADER_LIGHTING.
option(RAVEN_ENABLE_LIGHTING_TOOLS "Enable the shader lighting's development tools" ${RAVEN_IMGUI_DEFAULT})

# CMake modules
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(CompilerWarnings)
# Before Dependencies, so libraries built from source get the same flags.
include(ShippingFlags)
include(Dependencies)

if(RAVEN_ENABLE_ASAN)
    include(Sanitizers)
endif()

# ── Main game target ──────────────────────────────────────────────
add_executable(raven
    src/main.cpp

    # Core
    src/core/fs.cpp
    src/core/game.cpp
    src/core/input.cpp
    src/core/paths.cpp
    src/core/save_data.cpp
    src/core/settings.cpp

    # Audio
    src/audio/audio_engine.cpp

    # Platform
    src/platform/steam.cpp

    # Rendering
    src/rendering/renderer.cpp
    src/rendering/bitmap_font.cpp
    src/rendering/sprite_sheet.cpp
    src/rendering/animation_library.cpp
    src/ecs/enemy_library.cpp
    src/rendering/tilemap.cpp
    src/rendering/tilemap_loader.cpp

    # ECS
    src/ecs/player_class.cpp

    # ECS Systems
    src/ecs/systems/movement_system.cpp
    src/ecs/systems/render_system.cpp
    src/ecs/systems/collision_system.cpp
    src/ecs/systems/input_system.cpp
    src/ecs/systems/light_system.cpp
    src/ecs/systems/cleanup_system.cpp
    src/ecs/systems/damage_system.cpp
    src/ecs/systems/animation_system.cpp
    src/ecs/systems/shooting_system.cpp
    src/ecs/systems/bullet_spawn.cpp
    src/ecs/systems/emitter_system.cpp
    src/ecs/systems/pickup_system.cpp
    src/ecs/systems/tilemap_render_system.cpp
    src/ecs/systems/tile_collision_system.cpp
    src/ecs/systems/ai_system.cpp
    src/ecs/systems/melee_system.cpp
    src/ecs/systems/dash_system.cpp
    src/ecs/systems/wave_system.cpp
    src/ecs/systems/hud_system.cpp
    src/ecs/systems/ground_slam_system.cpp
    src/ecs/systems/charged_shot_system.cpp
    src/ecs/systems/concussion_shot_system.cpp

    # Patterns
    src/patterns/pattern_library.cpp

    # Scenes
    src/scenes/scene_manager.cpp
    src/scenes/game_scene.cpp
    src/scenes/title_scene.cpp
    src/scenes/game_over_scene.cpp
    src/scenes/victory_scene.cpp
    src/scenes/char_select_scene.cpp
    src/scenes/pause_scene.cpp
    src/scenes/options_scene.cpp
)

target_include_directories(raven PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(raven PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    EnTT::EnTT
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    LDtkLoader::LDtkLoader
)

if(RAVEN_ENABLE_IMGUI)
    target_link_libraries(raven PRIVATE imgui::imgui)
    target_compile_definitions(raven PRIVATE RAVEN_ENABLE_IMGUI)
    target_sources(raven PRIVATE src/debug/debug_overlay.cpp)
endif()

if(RAVEN_PLATFORM_CONSOLE)
    target_compile_definitions(raven PRIVATE RAVEN_PLATFORM_CONSOLE)
endif()

if(RAVEN_ENABLE_SHADER_LIGHTING)
    target_compile_definitions(raven PRIVATE RAVEN_ENABLE_SHADER_LIGHTING)
    target_sources(raven PRIVATE src/rendering/lighting_pass.cpp
                                 src/rendering/lighting_tables.cpp)
    if(RAVEN_ENABLE_LIGHTING_TOOLS)
        target_compile_definitions(raven PRIVATE RAVEN_ENABLE_LIGHTING_TOOLS)
        target_sources(raven PRIVATE src/debug/lighting_benchmark.cpp
                                     src/debug/lighting_check.cpp)
    endif()
endif()

if(RAVEN_ENABLE_STEAM)
    include(Steamworks)
    target_link_libraries(raven PRIVATE steamworks::steamworks)
    target_compile_definitions(raven PRIVATE RAVEN_ENABLE_STEAM)
endif()

raven_set_warnings(raven)
raven_set_shipping_flags(raven)

# Make assets available next to the built binary (SDL_GetBasePath lookup).
# Symlinks need developer mode on Windows, so copy there instead.
if(WIN32)
    add_custom_command(TARGET raven POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:raven>/assets
        COMMENT "Copying assets directory"
    )
    # Shared dependencies (SDL3.dll, SDL3_image.dll) must sit next to the exe
    add_custom_command(TARGET raven POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:raven> $<TARGET_FILE_DIR:raven>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying runtime DLLs"
    )
else()
    add_custom_command(TARGET raven POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            ${CMAKE_SOURCE_DIR}/assets
            ${CMAKE_BINARY_DIR}/bin/assets
        COMMENT "Symlinking assets directory"
    )
endif()

# ── Tests ─────────────────────────────────────────────────────────
if(RAVEN_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ── Install / Package ─────────────────────────────────────────────
# The game resolves assets relative to the executable (SDL_GetBasePath),
# so the assets directory must sit next to the binary in packages.
install(TARGETS raven RUNTIME DESTINATION .)
install(DIRECTORY assets/ DESTINATION assets
        PATTERN ".gitkeep" EXCLUDE
        PATTERN ".exported" EXCLUDE) # the art export script's list of its outputs
if(WIN32)
    # Dependencies are excluded from install, so ship their DLLs explicitly.
    install(FILES $<TARGET_RUNTIME_DLLS:raven> DESTINATION .)
endif()

set(CPACK_PACKAGE_NAME "raven")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_GENERATOR "ZIP;TGZ")
include(CPack)
