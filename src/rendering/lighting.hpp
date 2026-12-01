#pragma once

// The plain data of the shader lighting (ADR-0028): what a level and the
// game say about light. Nothing here touches the GPU, so it is built with
// or without RAVEN_ENABLE_SHADER_LIGHTING; the pass that draws with it is
// in lighting_pass.hpp.

#include <SDL3/SDL.h>

#include <algorithm>
#include <iterator>
#include <string>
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
/// The first. With the lighting's development tools built in
/// (RAVEN_ENABLE_LIGHTING_TOOLS), the environment variable
/// RAVEN_LIGHTING_TABLES names another by its index.
/// @return An index into LIGHTING_TABLE_SETS.
[[nodiscard]] inline int default_table_set() {
#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    const char* value = SDL_getenv("RAVEN_LIGHTING_TABLES");
    const int last =
        static_cast<int>(sizeof(LIGHTING_TABLE_SETS) / sizeof(LIGHTING_TABLE_SETS[0])) - 1;
    return value ? std::clamp(SDL_atoi(value), 0, last) : 0;
#else
    return 0;
#endif
}

/// @brief What the user's choice of SDL render driver means for lighting.
enum class GpuRendererChoice {
    Try,    ///< No choice made: use the gpu renderer if lighting works well on it.
    Insist, ///< The gpu renderer was asked for by name: use it whatever it runs on.
    Never,  ///< Another renderer was asked for: leave lighting off.
};

/// @brief Read the user's choice of render driver.
/// @param hint The value of SDL_HINT_RENDER_DRIVER (the environment
///        variable SDL_RENDER_DRIVER): a comma-separated list, or null.
/// @return Whether lighting may, must or must not use the gpu renderer.
[[nodiscard]] inline GpuRendererChoice gpu_renderer_choice(const char* hint) {
    if (!hint || !*hint) {
        return GpuRendererChoice::Try;
    }
    std::string_view rest{hint};
    while (true) {
        const size_t comma = rest.find(',');
        if (rest.substr(0, comma) == "gpu") {
            return GpuRendererChoice::Insist;
        }
        if (comma == std::string_view::npos) {
            return GpuRendererChoice::Never;
        }
        rest.remove_prefix(comma + 1);
    }
}

/// @brief Whether a GPU device is a software one, by its name.
///
/// SDL's gpu renderer accepts a software Vulkan or Direct3D device, which
/// draws the whole game on the CPU: far slower than the ordinary renderer
/// on the same machine's graphics hardware.
/// @param device_name The device's name, as SDL_PROP_GPU_DEVICE_NAME_STRING gives it.
/// @return True for Mesa's llvmpipe and lavapipe, SwiftShader and Microsoft's WARP.
[[nodiscard]] inline bool is_software_gpu(std::string_view device_name) {
    constexpr std::string_view SOFTWARE_NAMES[] = {"llvmpipe", "lavapipe", "swiftshader",
                                                   "basic render", "software"};
    const auto contains = [device_name](std::string_view word) {
        const auto found = std::search(
            device_name.begin(), device_name.end(), word.begin(), word.end(),
            [](char a, char b) { return SDL_tolower(static_cast<unsigned char>(a)) == b; });
        return found != device_name.end();
    };
    return std::any_of(std::begin(SOFTWARE_NAMES), std::end(SOFTWARE_NAMES), contains);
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

/// @brief Set what a level says about its own light.
///
/// A level that names no tables gets the default set, and one that gives
/// no ambient light the default ambient: nothing carries over from the
/// room before.
/// @param settings The settings to change.
/// @param lighting The level's "lighting" field: the id of a table set, or null.
/// @param ambient The level's "ambient" field: ramp steps as text, or null.
/// @return False if the level names a table set there is not; it then
///         gets the default set.
inline bool apply_level_lighting(LightingSettings& settings, const std::string* lighting,
                                 const std::string* ambient) {
    bool known = true;
    settings.table_set = default_table_set();
    if (lighting) {
        if (const int set = table_set_named(*lighting); set >= 0) {
            settings.table_set = set;
        } else {
            known = false;
        }
    }
    settings.ambient = ambient ? SDL_atoi(ambient->c_str()) : LightingSettings{}.ambient;
    return known;
}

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
