#include "ecs/systems/light_system.hpp"

#include "ecs/components.hpp"

#include <cmath>
#include <cstdint>

namespace raven::systems {

namespace {

/// Where an entity is drawn this frame: between its last two fixed steps.
SDL_FPoint drawn_position(const Transform2D& tf, const PreviousTransform* prev, float alpha) {
    if (!prev) {
        return {tf.x, tf.y};
    }
    return {prev->x + (tf.x - prev->x) * alpha, prev->y + (tf.y - prev->y) * alpha};
}

} // namespace

void gather_lights(entt::registry& reg, const LightingSettings& settings, float seconds,
                   float alpha, std::vector<Light>& out) {
    out.clear();

    // The light of a fire swells and sinks slowly and sways a little, as
    // two slow waves of different length so it does not visibly repeat;
    // each fire is out of step with the others.
    if (settings.fire_level > 0) {
        const auto flicker = static_cast<float>(settings.fire_flicker);
        for (auto [entity, fire, tf] : reg.view<Fire, Transform2D>().each()) {
            const float breath = 0.6f * std::sin(seconds * 1.9f + fire.phase) +
                                 0.4f * std::sin(seconds * 3.1f + fire.phase * 1.7f);
            const float sway = std::sin(seconds * 1.3f + fire.phase * 0.6f);
            out.push_back({tf.x + 1.5f * sway, tf.y + 0.8f * breath,
                           static_cast<float>(settings.fire_radius) + 0.5f * flicker * breath,
                           settings.fire_level + static_cast<int>(std::lround(flicker * breath)),
                           LightTint::Warm});
        }
    }

    if (settings.player_zones > 0) {
        for (auto [entity, player, tf] : reg.view<Player, Transform2D>().each()) {
            const SDL_FPoint at = drawn_position(tf, reg.try_get<PreviousTransform>(entity), alpha);
            out.push_back({at.x, at.y, static_cast<float>(settings.player_radius),
                           settings.player_zones * 16, LightTint::None});
        }
    }

    if (settings.bullet_level > 0) {
        // Each bullet's light jumps between strengths about twelve times a
        // second, on its own rhythm: a crackle, like a spark
        const auto crackle_beat = static_cast<std::uint64_t>(seconds * 12.f);
        for (auto [entity, bullet, tf] : reg.view<Bullet, Transform2D>().each()) {
            const std::uint64_t h =
                (crackle_beat + static_cast<std::uint64_t>(entt::to_integral(entity)) * 7919u) *
                0x9E3779B97F4A7C15ull;
            const int jump = static_cast<int>((h >> 58) % 5) - 2; // -2..2
            const SDL_FPoint at = drawn_position(tf, reg.try_get<PreviousTransform>(entity), alpha);
            // Enemy fire is electric: its light is the cool one
            out.push_back(
                {at.x, at.y, static_cast<float>(settings.bullet_radius),
                 settings.bullet_level + jump * settings.bullet_crackle / 2,
                 bullet.owner == Bullet::Owner::Enemy ? LightTint::Cool : LightTint::None});
        }
    }
}

} // namespace raven::systems
