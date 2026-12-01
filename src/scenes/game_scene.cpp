#include "scenes/game_scene.hpp"

#include "core/fs.hpp"
#include "core/game.hpp"
#include "core/paths.hpp"
#include "core/string_id.hpp"
#include "ecs/components.hpp"
#include "ecs/player_class.hpp"
#include "ecs/systems/ai_system.hpp"
#include "ecs/systems/animation_system.hpp"
#include "ecs/systems/charged_shot_system.hpp"
#include "ecs/systems/cleanup_system.hpp"
#include "ecs/systems/collision_system.hpp"
#include "ecs/systems/concussion_shot_system.hpp"
#include "ecs/systems/damage_system.hpp"
#include "ecs/systems/dash_system.hpp"
#include "ecs/systems/emitter_system.hpp"
#include "ecs/systems/ground_slam_system.hpp"
#include "ecs/systems/hud_system.hpp"
#include "ecs/systems/input_system.hpp"
#include "ecs/systems/light_system.hpp"
#include "ecs/systems/melee_system.hpp"
#include "ecs/systems/movement_system.hpp"
#include "ecs/systems/pickup_system.hpp"
#include "ecs/systems/render_system.hpp"
#include "ecs/systems/shooting_system.hpp"
#include "ecs/systems/tile_collision_system.hpp"
#include "ecs/systems/tilemap_render_system.hpp"
#include "ecs/systems/wave_system.hpp"
#include "rendering/animation_library.hpp"
#include "rendering/lighting.hpp"
#include "rendering/sheet_ids.hpp"
#include "scenes/game_over_scene.hpp"
#include "scenes/pause_scene.hpp"
#include "scenes/title_scene.hpp"
#include "scenes/victory_scene.hpp"

#include <SDL3/SDL.h>
#include <spdlog/spdlog.h>

#include <cmath>
#include <random>

namespace raven {

#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
namespace {

/// Fixed steps between looks at the mockup's file for a change.
constexpr int MOCKUP_WATCH_STEPS = 60;

} // namespace
#endif

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
namespace {

/// Seconds of the flame's clip a fire is ahead for each radian of its phase.
constexpr float FIRE_PHASE_SECONDS = 0.1f;
/// Pixels from a fire's place down to the bottom edge of its frame.
constexpr int FIRE_BASE_BELOW = 4;

} // namespace
#endif

GameScene::GameScene(ClassId::Id player_class) : selected_class_(player_class) {}

void GameScene::on_enter(Game& game) {
    spdlog::info("Entered game scene");

    game.input().set_renderer(game.renderer().sdl_renderer());
    game.input().set_window(game.renderer().sdl_window());

    auto& interner = game.registry().ctx().get<StringInterner>();
    pattern_lib_.set_interner(interner);
    pattern_lib_.load_manifest(paths::asset("assets/data/patterns/manifest.json"));

    // Rebuilt every run, so edits to enemies.json apply from the next run
    enemy_lib_ = EnemyLibrary{};
    enemy_lib_.load_file(paths::asset("assets/data/enemies.json"));

    // Seed from SDL's clocks rather than std::random_device: some console
    // standard libraries implement the latter as a constant or throw.
    const auto seed = static_cast<std::uint32_t>(SDL_GetPerformanceCounter() ^ SDL_GetTicksNS());
    game.registry().ctx().emplace<std::mt19937>(seed);
    game.registry().ctx().emplace<AudioQueue>();

    // Erase any stale GameState first: ctx().emplace is a no-op when the
    // value already exists, and the victory path (swap to TitleScene) does
    // not go through GameOverScene::on_exit, which normally erases it.
    game.registry().ctx().erase<GameState>();
    auto& game_state = game.registry().ctx().emplace<GameState>();
    game_state.player_class = selected_class_;

    // Load stage manifest
    stage_loader_.load_manifest(paths::asset("assets/data/stages/stage_manifest.json"));
    current_stage_ = 0;

    spawn_player(game);

    // Enter first room
    const auto* stage = stage_loader_.get(current_stage_);
    bool has_room = stage != nullptr;
    std::string first_room = stage ? stage->level : std::string{};
#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    // Work on the lighting can start in another room, to look at a palette
    // lit: `just lit-live` names the forest edge's test room. The first
    // stage's waves still run there.
    if (const char* room = SDL_getenv("RAVEN_START_ROOM"); room && *room) {
        first_room = room;
        has_room = true;
    }
    // A painted mockup can stand in for that room's tiles: `just mockup-lit`.
    mockup_path_.clear();
    if (const char* picture = SDL_getenv("RAVEN_MOCKUP"); picture && *picture) {
        mockup_path_ = picture;
        mockup_room_ = first_room;
    }
#endif
    if (has_room) {
        enter_room(game, first_room);
    } else {
        // Fallback: load the test room if no stages available
        tilemap_.load(game.renderer().sdl_renderer(), paths::asset("assets/maps/raven.ldtk"),
                      "Test_Room");
    }
}

void GameScene::on_exit(Game& game) {
    game.registry().clear();
    spdlog::info("Exited game scene");
}

void GameScene::spawn_player(Game& game) {
    auto& reg = game.registry();
    auto& interner = reg.ctx().get<StringInterner>();
    auto player = reg.create();

    float spawn_x = static_cast<float>(Renderer::VIRTUAL_WIDTH) / 2.f;
    float spawn_y = static_cast<float>(Renderer::VIRTUAL_HEIGHT) / 2.f;
    if (tilemap_.is_loaded()) {
        if (const auto* start = tilemap_.find_spawn("PlayerStart")) {
            spawn_x = start->x;
            spawn_y = start->y;
        }
    }

    reg.emplace<Transform2D>(player, spawn_x, spawn_y);
    reg.emplace<PreviousTransform>(player, spawn_x, spawn_y);
    reg.emplace<Velocity>(player);
    reg.emplace<Player>(player);
    reg.emplace<Health>(player, 1.f, 1.f);
    reg.emplace<CircleHitbox>(player, 6.f, 0.f, 2.f);
    reg.emplace<RectHitbox>(player, 12.f, 14.f, 0.f, 2.f);
    // A size of 0 draws the sheet's frame size (config.json), so a class
    // sheet with larger frames needs no change here
    reg.emplace<Sprite>(player, interner.intern(sheets::PLAYER), 0, 0, 0, 0, 10, false, 0.f, -5.f);
    reg.emplace<Animation>(player, Animation{interner.intern(clips::IDLE)});
    reg.emplace<AimDirection>(player, 1.f, 0.f);
    reg.emplace<ShootCooldown>(player, 0.f, 0.2f);
    reg.emplace<MeleeCooldown>(player);
    reg.emplace<DashCooldown>(player);
    auto& weapon = reg.emplace<Weapon>(player);
    weapon.bullet_sheet = interner.intern(sheets::PROJECTILES);

    // Apply class recipe
    switch (selected_class_) {
    case ClassId::Id::Brawler:
        apply_brawler(reg, player);
        break;
    case ClassId::Id::Sharpshooter:
        apply_sharpshooter(reg, player);
        break;
    case ClassId::Id::Knight:
        apply_knight(reg, player);
        break;
    }

    spdlog::debug("Player spawned at ({}, {})", spawn_x, spawn_y);
}

void GameScene::enter_room(Game& game, const std::string& level) {
    clear_room_entities(game);

    // Reload tilemap
    tilemap_ = Tilemap{};
    if (!tilemap_.load(game.renderer().sdl_renderer(), paths::asset("assets/maps/raven.ldtk"),
                       level)) {
        spdlog::error("Room '{}' failed to load; check that the level exists in raven.ldtk", level);
    }

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    // A level names its own lighting in LDtk: which tables, and how dark.
    // A level that names none gets the defaults. The debug overlay can
    // still change either until the next room.
    {
        auto& lighting = game.registry().ctx().emplace<LightingSettings>();
        const std::string* name = tilemap_.level_field(Tilemap::LIGHTING_FIELD);
        if (!apply_level_lighting(lighting, name, tilemap_.level_field(Tilemap::AMBIENT_FIELD))) {
            spdlog::warn("Room '{}' asks for lighting '{}', which is not a table set", level,
                         *name);
        }
        spdlog::info("Room '{}' is lit with the '{}' tables at ambient {}", level,
                     LIGHTING_TABLE_SETS[lighting.table_set].id, lighting.ambient);
    }
#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    showing_mockup_ = !mockup_path_.empty() && level == mockup_room_;
    if (showing_mockup_) {
        mockup_time_ = fs::modified_time(mockup_path_);
        tilemap_.show_picture(game.renderer().sdl_renderer(), mockup_path_);
    }
#endif
    // Fires are entities of the room: cleared with it, and out of step
    // with each other by where they come in the level.
    {
        auto& reg = game.registry();
        float phase = 0.f;
        for (const auto* placed : tilemap_.find_all_spawns("Fire")) {
            const auto fire = reg.create();
            reg.emplace<Transform2D>(fire, placed->x, placed->y);
            reg.emplace<Fire>(fire, phase);
            phase += 2.4f;
        }
    }
#endif

    // Reposition player to PlayerStart
    auto& reg = game.registry();
    auto player_view = reg.view<Player, Transform2D, PreviousTransform>();
    for (auto [entity, player, tf, prev] : player_view.each()) {
        float spawn_x = static_cast<float>(Renderer::VIRTUAL_WIDTH) / 2.f;
        float spawn_y = static_cast<float>(Renderer::VIRTUAL_HEIGHT) / 2.f;
        if (const auto* start = tilemap_.find_spawn("PlayerStart")) {
            spawn_x = start->x;
            spawn_y = start->y;
        }
        tf.x = spawn_x;
        tf.y = spawn_y;
        prev.x = spawn_x;
        prev.y = spawn_y;
    }

    // Spawn Exit entities from tilemap
    auto& interner = reg.ctx().get<StringInterner>();
    auto exit_spawns = tilemap_.find_all_spawns("Exit");
    for (const auto* sp : exit_spawns) {
        std::string target;
        auto it = sp->fields.find("target_level");
        if (it != sp->fields.end()) {
            target = it->second;
        }

        auto exit_entity = reg.create();
        reg.emplace<Transform2D>(exit_entity, sp->x, sp->y);
        reg.emplace<CircleHitbox>(exit_entity, 12.f);
        reg.emplace<Sprite>(exit_entity, interner.intern(sheets::PROPS),
                            sheets::PROP_FRAME_EXIT_CLOSED, 0, 16, 16, 1);
        reg.emplace<Exit>(exit_entity, Exit{std::move(target), false});
    }
    if (exit_spawns.empty()) {
        spdlog::error("Room '{}' has no Exit entity, so the run can't continue past it", level);
    }

    // Reset wave state
    const auto* stage = stage_loader_.get(current_stage_);
    auto& state = reg.ctx().get<GameState>();
    state.current_wave = 0;
    state.total_waves = stage ? static_cast<int>(stage->waves.size()) : 0;
    state.room_cleared = false;

    // Spawn wave 0
    if (stage && !stage->waves.empty()) {
        systems::spawn_wave(reg, tilemap_, *stage, 0, pattern_lib_, enemy_lib_);
    }

    spdlog::info("Entered room '{}'", level);
}

void GameScene::clear_room_entities(Game& game) {
    auto& reg = game.registry();

    // Destroy all entities except the player
    std::vector<entt::entity> to_destroy;
    auto& entities = reg.storage<entt::entity>();
    for (auto entity : entities) {
        if (reg.valid(entity) && !reg.any_of<Player>(entity)) {
            to_destroy.push_back(entity);
        }
    }
    for (auto entity : to_destroy) {
        if (reg.valid(entity)) {
            reg.destroy(entity);
        }
    }
}

void GameScene::update(Game& game, float dt) {
    auto& reg = game.registry();
    const auto& input = game.input().state();
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    {
        auto& clock = reg.ctx().emplace<LightClock>();
        clock.seconds = std::fmod(clock.seconds + dt, 3600.f);
    }
#endif
#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    // Show the mockup again when its file is written, so saving in the
    // paint program changes the room.
    if (showing_mockup_ && ++mockup_watch_ >= MOCKUP_WATCH_STEPS) {
        mockup_watch_ = 0;
        if (const auto now = fs::modified_time(mockup_path_); now != 0 && now != mockup_time_) {
            mockup_time_ = now;
            tilemap_.show_picture(game.renderer().sdl_renderer(), mockup_path_);
        }
    }
#endif

    // Run ECS systems in order
    systems::update_charged_shot(reg, input, dt);
    systems::update_input(reg, input, dt);
    // Dash before melee: pressing both on one tick starts the dash first,
    // so the melee is the Knight's spin.
    systems::update_dash(reg, input, dt);
    systems::update_melee(reg, input, tilemap_, pattern_lib_, dt);
    systems::update_ground_slam(reg, input, tilemap_, dt);
    systems::update_concussion_shot(reg, input, tilemap_, dt);
    systems::update_shooting(reg, input, dt);
    systems::update_emitters(reg, pattern_lib_, dt);
    systems::update_ai(reg, tilemap_, dt);

    systems::update_player_animation(reg);
    systems::update_animation(reg, dt);
    systems::update_movement(reg, dt);
    systems::update_tile_collision(reg, tilemap_);
    systems::update_bullet_walls(reg, tilemap_);
    systems::update_collision(reg);
    systems::update_pickups(reg);
    systems::update_weapon_decay(reg, dt);
    systems::update_damage(reg, pattern_lib_, dt);
    systems::update_cleanup(reg, dt, Renderer::VIRTUAL_WIDTH, Renderer::VIRTUAL_HEIGHT);

    // Wave clear check + next wave spawn
    const auto* stage = stage_loader_.get(current_stage_);
    if (stage) {
        systems::update_waves(reg, tilemap_, *stage, pattern_lib_, enemy_lib_, dt);
    }

    // Forward sound requests pushed by the systems above to the engine.
    // Dedupe per tick: N same-tick copies of one effect play sample-aligned
    // and sum to N-times amplitude (a distorted pop, not a louder hit) —
    // e.g. one shotgun burst hitting five enemies at once.
    if (auto* audio_queue = reg.ctx().find<AudioQueue>()) {
        static_assert(static_cast<uint32_t>(Sfx::Count) <= 32,
                      "played_mask is 32 bits; widen it before growing Sfx");
        uint32_t played_mask = 0;
        for (Sfx sfx : audio_queue->events) {
            const uint32_t bit = 1u << static_cast<uint32_t>(sfx);
            if (played_mask & bit) {
                continue;
            }
            played_mask |= bit;
            game.audio().play(sfx_sound_name(sfx));
        }
        audio_queue->events.clear();
    }

    // Game over check. Runs before the exit check: the player entity
    // outlives its final death, and touching an exit on that same tick must
    // not count as clearing the stage.
    auto* game_state = reg.ctx().find<GameState>();
    if (game_state && game_state->game_over) {
        game.scenes().swap(std::make_unique<GameOverScene>(), game);
        return;
    }

    // Exit overlap check — room transition. Rooms follow the stage list;
    // an exit's target_level is only checked against it.
    if (const auto* exit = systems::check_exit_overlap(reg)) {
        const auto* next = stage_loader_.get(current_stage_ + 1);
        const std::string expected = next ? next->level : std::string{};
        if (!exit->target_level.empty() && exit->target_level != expected) {
            spdlog::warn("Exit targets level '{}' but the next stage uses '{}'; following the "
                         "stage list",
                         exit->target_level, next ? expected : "(none: final stage)");
        }

        current_stage_++;
        if (next) {
            enter_room(game, next->level);
        } else {
            // Final stage cleared
            game.scenes().swap(std::make_unique<VictoryScene>(), game);
        }
        return;
    }

    // Pause: push the overlay; this scene stops updating but keeps rendering.
    // Losing the controller pauses too, so a flat battery or a pulled cable
    // doesn't leave the player standing in the bullets.
    if (input.pause_pressed || input.gamepad_lost) {
        game.scenes().push(std::make_unique<PauseScene>(), game);
        return;
    }
}

void GameScene::on_suspend(Game& game) {
    // Only when this scene is live: an overlay (pause/options) on top
    // already means gameplay is frozen.
    if (game.scenes().is_top(this)) {
        game.scenes().push(std::make_unique<PauseScene>(), game);
    }
}

void GameScene::render(Game& game) {
    auto* r = game.renderer().sdl_renderer();

    // Dark background
    SDL_SetRenderDrawColor(r, 8, 8, 24, 255);
    SDL_RenderClear(r);

    // Render tilemap as background layer
    systems::render_tilemap(tilemap_, r);

    // Render all sprites via ECS (interpolated). While an overlay (pause)
    // is on top, this scene no longer ticks, so snap to current positions —
    // a varying alpha would make sprites shimmer between prev and current.
    float alpha = game.scenes().is_top(this) ? game.clock().interpolation_alpha : 1.f;
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    // By default only the tiles are lit: sprites are drawn onto the lit
    // room, so players, enemies and bullets keep the colours they were
    // drawn in whatever the light is doing.
    const bool light_sprites = game.registry().ctx().emplace<LightingSettings>().light_sprites;
    bool lit = !light_sprites && apply_lighting(game, alpha);
    systems::render_sprites(game.registry(), r, game.sprites(), alpha);
    if (light_sprites) {
        lit = apply_lighting(game, alpha);
    }
    // Unlit, the room is drawn exactly as a build without lighting draws it
    if (lit) {
        draw_fires(game);
    }
#else
    systems::render_sprites(game.registry(), r, game.sprites(), alpha);
#endif

    // HUD overlay
    render_hud(game);
}

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
bool GameScene::apply_lighting(Game& game, float alpha) {
    auto& reg = game.registry();
    const auto& settings = reg.ctx().emplace<LightingSettings>();
    if (!settings.enabled) {
        return false;
    }

    // Persistent scratch buffer, as the sprite renderer keeps.
    auto& lights = reg.ctx().emplace<std::vector<Light>>();
    systems::gather_lights(reg, settings, reg.ctx().emplace<LightClock>().seconds, alpha, lights);
    return game.renderer().apply_lighting(settings, lights);
}

void GameScene::draw_fires(Game& game) {
    // The flame's "burn" clip (art/vfx/fire.aseprite), drawn after the
    // lighting pass, so it is not lit itself. The fires have no Sprite:
    // they run on the light's clock, each a little out of step with the
    // others, as their light is.
    auto& reg = game.registry();
    auto& interner = reg.ctx().get<StringInterner>();
    const StringId sheet_id = interner.intern(sheets::FIRE);
    const auto* sheet = game.sprites().get(sheet_id);
    if (!sheet) {
        return;
    }
    const auto* library = reg.ctx().find<AnimationLibrary>();
    const auto* clip = library ? library->get(sheet_id, interner.intern(clips::BURN)) : nullptr;
    const float seconds = reg.ctx().emplace<LightClock>().seconds;
    auto* r = game.renderer().sdl_renderer();
    for (auto [entity, fire, tf] : reg.view<Fire, Transform2D>().each()) {
        const auto* frame =
            clip ? frame_at(*clip, seconds + fire.phase * FIRE_PHASE_SECONDS) : nullptr;
        // The fire's place is the heart of the flame: the sheet's frame is
        // drawn with its bottom centre a little below that.
        const int x = static_cast<int>(std::floor(tf.x)) - sheet->frame_width() / 2;
        const int y = static_cast<int>(std::floor(tf.y)) - sheet->frame_height() + FIRE_BASE_BELOW;
        sheet->draw(r, frame ? frame->frame_x : 0, frame ? frame->frame_y : 0, x, y);
    }
}
#endif

void GameScene::render_hud(Game& game) {
    systems::render_hud(game.registry(), game.renderer().sdl_renderer(), game.font());
}

} // namespace raven
