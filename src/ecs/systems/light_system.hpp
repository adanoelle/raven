#pragma once

#include "rendering/lighting.hpp"

#include <entt/entt.hpp>

#include <vector>

namespace raven::systems {

/// @brief Gather the lights the world gives off this frame.
///
/// Fires give warm light that swells and sways, each player the light the
/// settings give them, and each bullet a small light that crackles; enemy
/// bullets give cool light. Positions are interpolated as sprites are.
/// @param reg The registry.
/// @param settings Radius and strength of each kind of light; a strength
///        of zero turns that kind off.
/// @param seconds Simulated time the moving lights are timed by.
/// @param alpha Interpolation factor between the last two fixed steps.
/// @param out Receives the lights; cleared first, its storage kept.
void gather_lights(entt::registry& reg, const LightingSettings& settings, float seconds,
                   float alpha, std::vector<Light>& out);

} // namespace raven::systems
