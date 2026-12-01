#include "ecs/components.hpp"
#include "ecs/systems/light_system.hpp"
#include "rendering/lighting.hpp"
#include "rendering/lighting_tables.hpp"

#include <entt/entt.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace raven;

namespace {

/// @brief Settings with every kind of light off, for a test to turn one on.
LightingSettings dark_settings() {
    LightingSettings settings;
    settings.fire_level = 0;
    settings.player_zones = 0;
    settings.bullet_level = 0;
    return settings;
}

/// @brief Create a bullet with a previous position, as the game's bullets have.
entt::entity make_bullet(entt::registry& reg, Bullet::Owner owner, float x, float y) {
    const auto bullet = reg.create();
    reg.emplace<Transform2D>(bullet, x, y);
    reg.emplace<PreviousTransform>(bullet, x, y);
    reg.emplace<Bullet>(bullet, owner);
    return bullet;
}

/// @brief A surface that is destroyed with its owner.
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

/// @brief A ramps table of the given size, every texel opaque black.
Surface make_ramps(int steps, int rows) {
    Surface ramps{SDL_CreateSurface(steps, rows, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
    SDL_FillSurfaceRect(ramps.get(), nullptr, 0xFF000000);
    return ramps;
}

/// @brief A reverse table that knows no colours.
Surface make_reverse(int size = REVERSE_TABLE_SIZE) {
    Surface reverse{SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
    SDL_ClearSurface(reverse.get(), 0.f, 0.f, 0.f, 0.f);
    return reverse;
}

/// @brief Make one colour of a reverse table known, as a ramp and a step.
void know(SDL_Surface* reverse, int x, int y, std::uint8_t ramp, std::uint8_t step) {
    auto* texel = static_cast<std::uint8_t*>(reverse->pixels) +
                  static_cast<size_t>(y) * static_cast<size_t>(reverse->pitch) +
                  static_cast<size_t>(x) * 4;
    texel[0] = ramp;
    texel[1] = step;
    texel[2] = 0;
    texel[3] = 255;
}

} // namespace

TEST_CASE("Tables without a description hold the ramps twice", "[lighting]") {
    const Surface ramps = make_ramps(24, 38);
    const Surface reverse = make_reverse();
    know(reverse.get(), 5, 7, 18, 23);

    std::string error;
    const auto layout = read_table_layout(ramps.get(), reverse.get(), nullptr, error);
    REQUIRE(layout);
    CHECK(layout->steps == 24);
    CHECK(layout->ramps == 19);
    CHECK(layout->layers == 2);
    CHECK(layout->cool_layer == 1);
    CHECK(layout->warm_layer == 0);
}

TEST_CASE("A description names the layers coloured light reads", "[lighting]") {
    const Surface ramps = make_ramps(24, 18);
    const Surface reverse = make_reverse();
    std::string error;

    const std::string both = R"({"layers": ["palette", "Electric", "Ember"], "steps": 24,
                                 "cubeLevels": 64})";
    auto layout = read_table_layout(ramps.get(), reverse.get(), &both, error);
    REQUIRE(layout);
    CHECK(layout->ramps == 6);
    CHECK(layout->layers == 3);
    CHECK(layout->cool_layer == 1);
    CHECK(layout->warm_layer == 2);

    // A light the game has no name for is carried but not read
    const std::string other = R"({"layers": ["palette", "Ember", "Moon"]})";
    layout = read_table_layout(ramps.get(), reverse.get(), &other, error);
    REQUIRE(layout);
    CHECK(layout->cool_layer == 0);
    CHECK(layout->warm_layer == 1);

    // No lights at all: one layer, and coloured light only brightens
    const std::string plain = R"({"layers": ["palette"]})";
    layout = read_table_layout(ramps.get(), reverse.get(), &plain, error);
    REQUIRE(layout);
    CHECK(layout->ramps == 18);
    CHECK(layout->cool_layer == 0);
    CHECK(layout->warm_layer == 0);
}

TEST_CASE("Tables the shader would read outside of are refused", "[lighting]") {
    const Surface ramps = make_ramps(24, 18);
    const Surface reverse = make_reverse();
    const std::string three = R"({"layers": ["palette", "Electric", "Ember"]})";
    std::string error;

    SECTION("a reverse table of another size") {
        const Surface small = make_reverse(256);
        CHECK_FALSE(read_table_layout(ramps.get(), small.get(), &three, error));
        CHECK_FALSE(error.empty());
    }
    SECTION("ramps that do not divide into the layers") {
        const Surface odd = make_ramps(24, 17);
        CHECK_FALSE(read_table_layout(odd.get(), reverse.get(), &three, error));
        CHECK_FALSE(error.empty());
    }
    SECTION("a reverse table naming a ramp there is not") {
        know(reverse.get(), 100, 200, 6, 0); // six ramps: 0 to 5
        CHECK_FALSE(read_table_layout(ramps.get(), reverse.get(), &three, error));
        CHECK_FALSE(error.empty());
    }
    SECTION("a reverse table naming a step there is not") {
        know(reverse.get(), 511, 511, 0, 24);
        CHECK_FALSE(read_table_layout(ramps.get(), reverse.get(), &three, error));
    }
    SECTION("a description that is not one") {
        for (const std::string bad : {"", "not json", "[]", "{}", R"({"layers": []})",
                                      R"({"layers": "Electric"})", R"({"layers": ["a", 2]})"}) {
            INFO("description: " << bad);
            CHECK_FALSE(read_table_layout(ramps.get(), reverse.get(), &bad, error));
        }
    }
    SECTION("a description of other tables") {
        const std::string steps = R"({"layers": ["palette"], "steps": 16})";
        CHECK_FALSE(read_table_layout(ramps.get(), reverse.get(), &steps, error));
        const std::string cube = R"({"layers": ["palette"], "cubeLevels": 32})";
        CHECK_FALSE(read_table_layout(ramps.get(), reverse.get(), &cube, error));
    }
    SECTION("a table that did not load") {
        CHECK_FALSE(read_table_layout(nullptr, reverse.get(), &three, error));
        CHECK_FALSE(read_table_layout(ramps.get(), nullptr, &three, error));
    }
}

TEST_CASE("The render driver the user asks for decides whether lighting may run", "[lighting]") {
    CHECK(gpu_renderer_choice(nullptr) == GpuRendererChoice::Try);
    CHECK(gpu_renderer_choice("") == GpuRendererChoice::Try);
    CHECK(gpu_renderer_choice("gpu") == GpuRendererChoice::Insist);
    CHECK(gpu_renderer_choice("vulkan,gpu,opengl") == GpuRendererChoice::Insist);
    CHECK(gpu_renderer_choice("opengl") == GpuRendererChoice::Never);
    CHECK(gpu_renderer_choice("direct3d11,opengl") == GpuRendererChoice::Never);
    CHECK(gpu_renderer_choice("gpux") == GpuRendererChoice::Never);
}

TEST_CASE("Software GPU devices are known by name", "[lighting]") {
    CHECK(is_software_gpu("llvmpipe (LLVM 19.1.7, 256 bits)"));
    CHECK(is_software_gpu("Lavapipe"));
    CHECK(is_software_gpu("SwiftShader Device (Subzero)"));
    CHECK(is_software_gpu("Microsoft Basic Render Driver"));
    CHECK_FALSE(is_software_gpu("NVIDIA GeForce RTX 3060"));
    CHECK_FALSE(is_software_gpu("AMD Radeon RX 6600 (RADV NAVI23)"));
    CHECK_FALSE(is_software_gpu("Intel(R) UHD Graphics 620"));
    CHECK_FALSE(is_software_gpu(""));
}

TEST_CASE("A level's lighting name finds its table set", "[lighting]") {
    CHECK(table_set_named("whole-game") == 0);
    CHECK(table_set_named("forest-edge") == 1);
    CHECK(table_set_named("Forest-Edge") == -1);
    CHECK(table_set_named("") == -1);
}

TEST_CASE("A level sets its own tables and ambient light", "[lighting]") {
    const std::string forest = "forest-edge";
    const std::string dark = "-9";
    LightingSettings settings;

    CHECK(apply_level_lighting(settings, &forest, &dark));
    CHECK(settings.table_set == 1);
    CHECK(settings.ambient == -9);

    // The next level says nothing: neither value carries over
    CHECK(apply_level_lighting(settings, nullptr, nullptr));
    CHECK(settings.table_set == 0);
    CHECK(settings.ambient == LightingSettings{}.ambient);

    // A name that is no table set is reported, and the level gets the default
    const std::string typo = "forest_edge";
    settings.table_set = 1;
    CHECK_FALSE(apply_level_lighting(settings, &typo, &dark));
    CHECK(settings.table_set == 0);
    CHECK(settings.ambient == -9);
}

TEST_CASE("Nothing gives light when every kind is off", "[lighting]") {
    entt::registry reg;
    const auto fire = reg.create();
    reg.emplace<Transform2D>(fire, 10.f, 10.f);
    reg.emplace<Fire>(fire);
    const auto player = reg.create();
    reg.emplace<Transform2D>(player, 20.f, 20.f);
    reg.emplace<Player>(player);
    make_bullet(reg, Bullet::Owner::Enemy, 30.f, 30.f);

    std::vector<Light> lights{Light{}}; // stale, from the frame before
    systems::gather_lights(reg, dark_settings(), 0.f, 1.f, lights);
    CHECK(lights.empty());
}

TEST_CASE("A fire gives warm light that stays within its flicker", "[lighting]") {
    entt::registry reg;
    const auto fire = reg.create();
    reg.emplace<Transform2D>(fire, 100.f, 60.f);
    reg.emplace<Fire>(fire, 2.4f);

    LightingSettings settings = dark_settings();
    settings.fire_level = 44;
    settings.fire_flicker = 6;
    settings.fire_radius = 54;

    std::vector<Light> lights;
    for (int step = 0; step < 600; ++step) {
        systems::gather_lights(reg, settings, static_cast<float>(step) / 120.f, 1.f, lights);
        REQUIRE(lights.size() == 1);
        CHECK(lights[0].tint == LightTint::Warm);
        CHECK(lights[0].level >= 44 - 6);
        CHECK(lights[0].level <= 44 + 6);
        CHECK(lights[0].radius >= 54.f - 3.f);
        CHECK(lights[0].radius <= 54.f + 3.f);
        CHECK(lights[0].x == Catch::Approx(100.f).margin(1.5f));
        CHECK(lights[0].y == Catch::Approx(60.f).margin(0.8f));
    }
}

TEST_CASE("Fires with different phases are out of step", "[lighting]") {
    entt::registry reg;
    for (const float phase : {0.f, 2.4f}) {
        const auto fire = reg.create();
        reg.emplace<Transform2D>(fire, 50.f, 50.f);
        reg.emplace<Fire>(fire, phase);
    }
    LightingSettings settings = dark_settings();
    settings.fire_level = 44;

    std::vector<Light> lights;
    systems::gather_lights(reg, settings, 1.f, 1.f, lights);
    REQUIRE(lights.size() == 2);
    CHECK(lights[0].radius != lights[1].radius);
}

TEST_CASE("The same moment gives the same lights", "[lighting]") {
    entt::registry reg;
    const auto fire = reg.create();
    reg.emplace<Transform2D>(fire, 100.f, 60.f);
    reg.emplace<Fire>(fire, 1.f);
    make_bullet(reg, Bullet::Owner::Enemy, 30.f, 30.f);

    LightingSettings settings;
    std::vector<Light> first;
    std::vector<Light> second;
    systems::gather_lights(reg, settings, 12.5f, 0.5f, first);
    systems::gather_lights(reg, settings, 12.5f, 0.5f, second);
    REQUIRE(first.size() == second.size());
    for (size_t i = 0; i < first.size(); ++i) {
        CHECK(first[i].x == second[i].x);
        CHECK(first[i].y == second[i].y);
        CHECK(first[i].radius == second[i].radius);
        CHECK(first[i].level == second[i].level);
    }
}

TEST_CASE("A player's light is drawn between their last two steps", "[lighting]") {
    entt::registry reg;
    const auto player = reg.create();
    reg.emplace<Transform2D>(player, 20.f, 40.f);
    reg.emplace<PreviousTransform>(player, 10.f, 20.f);
    reg.emplace<Player>(player);

    LightingSettings settings = dark_settings();
    settings.player_zones = 3;
    settings.player_radius = 80;

    std::vector<Light> lights;
    systems::gather_lights(reg, settings, 0.f, 0.25f, lights);
    REQUIRE(lights.size() == 1);
    CHECK(lights[0].x == Catch::Approx(12.5f));
    CHECK(lights[0].y == Catch::Approx(25.f));
    CHECK(lights[0].radius == 80.f);
    CHECK(lights[0].level == 48); // sixteenths of a step
    CHECK(lights[0].tint == LightTint::None);
}

TEST_CASE("Enemy bullets give cool light and player bullets plain light", "[lighting]") {
    entt::registry reg;
    make_bullet(reg, Bullet::Owner::Enemy, 30.f, 30.f);
    make_bullet(reg, Bullet::Owner::Player, 60.f, 30.f);

    LightingSettings settings = dark_settings();
    settings.bullet_level = 40;
    settings.bullet_crackle = 10;

    std::vector<Light> lights;
    systems::gather_lights(reg, settings, 0.f, 1.f, lights);
    REQUIRE(lights.size() == 2);
    for (const Light& light : lights) {
        CHECK(light.tint == (light.x < 45.f ? LightTint::Cool : LightTint::None));
        CHECK(light.level >= 40 - 10);
        CHECK(light.level <= 40 + 10);
    }
}

TEST_CASE("A bullet's light is steady when the crackle is zero", "[lighting]") {
    entt::registry reg;
    make_bullet(reg, Bullet::Owner::Enemy, 30.f, 30.f);

    LightingSettings settings = dark_settings();
    settings.bullet_level = 40;
    settings.bullet_crackle = 0;

    std::vector<Light> lights;
    for (int beat = 0; beat < 24; ++beat) {
        systems::gather_lights(reg, settings, static_cast<float>(beat) / 12.f, 1.f, lights);
        REQUIRE(lights.size() == 1);
        CHECK(lights[0].level == 40);
    }
}
