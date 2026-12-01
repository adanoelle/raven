#pragma once

// The plain data of the shader lighting (ADR-0028): what a level and the
// game say about light. Nothing here touches the GPU, so it is built with
// or without RAVEN_ENABLE_SHADER_LIGHTING; the pass that draws with it is
// in lighting_pass.hpp.

#include <SDL3/SDL.h>

#include <algorithm>
#include <string_view>

namespace raven {

/// @brief One set of lookup tables: a directory holding ramps.png and
/// reverse.png, and table.json when Pigment wrote them.
struct LightingTableSet {
    const char* id;        ///< What a level calls it, in its "lighting" field in LDtk.
    const char* name;      ///< What the debug overlay calls it.
    const char* directory; ///< Relative to the executable, as paths::asset() takes it.
    bool described;        ///< Whether Pigment wrote them, and table.json with them.
};

/// The table sets a level can ask for.
inline constexpr LightingTableSet LIGHTING_TABLE_SETS[] = {
    {"whole-game", "Whole game (guessed from the art)", "assets/data/lighting", false},
    {"forest-edge", "Forest edge (from Pigment)", "assets/data/lighting/forest-edge", true},
};

/// @brief Find a table set by the name levels use for it.
/// @param id The value of a level's "lighting" field.
/// @return An index into LIGHTING_TABLE_SETS, or -1 if no set has that name.
[[nodiscard]] inline int table_set_named(std::string_view id) {
    int index = 0;
    for (const auto& set : LIGHTING_TABLE_SETS) {
        if (id == set.id) {
            return index;
        }
        ++index;
    }
    return -1;
}

/// @brief The table set for a level that names none.
///
/// The first, unless the environment variable RAVEN_LIGHTING_TABLES names
/// another by its index, as `just lit-live` does.
/// @return An index into LIGHTING_TABLE_SETS.
[[nodiscard]] inline int default_table_set() {
    const char* value = SDL_getenv("RAVEN_LIGHTING_TABLES");
    const int last =
        static_cast<int>(sizeof(LIGHTING_TABLE_SETS) / sizeof(LIGHTING_TABLE_SETS[0])) - 1;
    return value ? std::clamp(SDL_atoi(value), 0, last) : 0;
}

/// @brief Tunable values for the shader lighting (ADR-0028).
///
/// Lives in the registry context so the debug overlay can change it.
struct LightingSettings {
    bool enabled = true;        ///< Run the lighting pass at all.
    int ambient = -4;           ///< Ramp steps added to every lit pixel; negative darkens.
    int dither_band = 8;        ///< 0 flat rings, 8 fully dithered falloff.
    int player_radius = 80;     ///< Radius of the light a player carries, in pixels.
    int player_zones = 0;       ///< Ramp steps that light adds at its centre; 0 is no light.
    int bullet_radius = 18;     ///< Radius of the light a bullet carries, in pixels.
    int bullet_level = 40;      ///< That light's strength at its centre, sixteenths of a step.
    int bullet_crackle = 10;    ///< How far each bullet's light jumps about that
                                ///< strength, sixteenths of a step; 0 is steady.
    int light_ceiling = 72;     ///< Most light one pixel takes however many lights
                                ///< overlap, in sixteenths of a step.
    int cool_full = 24;         ///< Cool light at which a pixel is fully tinted,
                                ///< sixteenths of a step; 0 turns the tint off.
    int warm_full = 24;         ///< The same for warm light.
    bool light_sprites = false; ///< Light sprites as well as tiles. Off, the pass
                                ///< runs before sprites are drawn: players,
                                ///< enemies and bullets keep their drawn colours.
    int fire_radius = 54;       ///< Radius of the light a placed fire gives, in pixels.
    int fire_level = 44;        ///< That light's strength at its centre, sixteenths of a step.
    int fire_flicker = 6;       ///< How far the strength swells and sinks, sixteenths of a step.
    int table_set = default_table_set(); ///< Which lookup tables to light with;
                                         ///< an index into LIGHTING_TABLE_SETS.
    int table_reloads = 0;               ///< Raise to read the tables from disk again.
};

/// @brief What colour a light gives to what it brightens.
///
/// Each coloured kind reads a layer of the ramps table, found by the name
/// Pigment gave it. Tables without that layer leave the light plain.
enum class LightTint {
    None, ///< Brightens only.
    Cool, ///< Electric light: the layer named COOL_LAYER_NAME.
    Warm, ///< Firelight: the layer named WARM_LAYER_NAME.
};

/// The names of the coloured lights' layers, as `pigment table --light` is given them.
inline constexpr const char* COOL_LAYER_NAME = "Electric";
inline constexpr const char* WARM_LAYER_NAME = "Ember";

/// Most light one pixel can hold, in sixteenths of a ramp step.
inline constexpr int MAX_LIGHT_LEVEL = 255;

/// @brief One light for one frame, in virtual-resolution pixels.
struct Light {
    float x = 0.f;                    ///< Centre X.
    float y = 0.f;                    ///< Centre Y.
    float radius = 0.f;               ///< Reach in pixels.
    int level = 0;                    ///< Light added at the centre, in sixteenths of a ramp step.
    LightTint tint = LightTint::None; ///< The colour it gives what it lights.
};

/// @brief Simulated seconds that moving lights are timed by.
///
/// Lives in the registry context and advances with the game's fixed step,
/// so lights hold still while the game is paused and repeat under replay.
struct LightClock {
    float seconds = 0.f; ///< Wraps every hour.
};

} // namespace raven
