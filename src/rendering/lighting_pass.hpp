#pragma once

#ifdef RAVEN_ENABLE_SHADER_LIGHTING

#include <SDL3/SDL.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace raven {

/// @brief One set of lookup tables: a directory holding ramps.png and
/// reverse.png, and table.json when Pigment wrote them.
struct LightingTableSet {
    const char* id;        ///< What a level calls it, in its "lighting" field in LDtk.
    const char* name;      ///< What the debug overlay calls it.
    const char* directory; ///< Relative to the executable, as paths::asset() takes it.
};

/// The table sets the prototype can switch between.
inline constexpr LightingTableSet LIGHTING_TABLE_SETS[] = {
    {"whole-game", "Whole game (guessed from the art)", "assets/data/lighting"},
    {"forest-edge", "Forest edge (from Pigment)", "assets/data/lighting/forest-edge"},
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

/// @brief Tunable values for the shader lighting prototype (ADR-0028).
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

/// @brief One light for one frame, in virtual-resolution pixels.
struct Light {
    float x = 0.f;                    ///< Centre X.
    float y = 0.f;                    ///< Centre Y.
    float radius = 0.f;               ///< Reach in pixels.
    int level = 0;                    ///< Light added at the centre, in sixteenths of a ramp step.
    LightTint tint = LightTint::None; ///< The colour it gives what it lights.
};

/// @brief Resolves the drawn world through the lighting shader.
///
/// A prototype behind RAVEN_ENABLE_SHADER_LIGHTING. It needs SDL's "gpu"
/// renderer; without one, init() fails and the game draws as it always has.
///
/// Lights are drawn as squares into a light buffer the size of the frame,
/// and the lighting shader reads the sum at each pixel. The cost of a light
/// is its area, and there is no limit on their number.
class LightingPass {
  public:
    static constexpr int MAX_LEVEL = 255; ///< Most light one pixel can hold, sixteenths.

    /// @brief Create the shader, load the lookup tables and build the render state.
    /// @param renderer The SDL renderer; must be the "gpu" renderer.
    /// @param ramps_path PNG of the ramps, one row per ramp.
    /// @param reverse_path PNG mapping colour to ramp and step.
    /// @param description_path JSON written beside the tables by `pigment
    ///        table`, which says how many layers the ramps have. Where there
    ///        is no such file the ramps are taken to have two: as drawn, and
    ///        under the cool light.
    /// @param width Width of the frames apply() will be given, in pixels.
    /// @param height Height of those frames.
    /// @return True when the pass is ready to use.
    bool init(SDL_Renderer* renderer, const std::string& ramps_path,
              const std::string& reverse_path, const std::string& description_path, int width,
              int height);

    /// @brief Release everything init() created.
    void shutdown();

    /// @brief Whether init() succeeded.
    /// @return True if apply() will do anything.
    [[nodiscard]] bool ready() const { return state_ != nullptr; }

    /// @brief Whether the loaded tables have a layer for warm light.
    /// @return True if a LightTint::Warm light tints what it lights.
    [[nodiscard]] bool has_warm_layer() const { return warm_layer_ > 0; }

    /// @brief Draw `source` into `target` through the lighting shader.
    /// @param source The world as drawn, in colour.
    /// @param target The render target that receives the lit frame.
    /// @param settings Ambient shift, dither band, light ceiling and tint.
    /// @param lights This frame's lights; any number.
    void apply(SDL_Texture* source, SDL_Texture* target, const LightingSettings& settings,
               const std::vector<Light>& lights);

    /// @brief Read back the light buffer as apply() last drew it.
    ///
    /// For checks: red is the light at each pixel in sixteenths of a step,
    /// green the cool part of it and blue the warm part.
    /// @return A new surface the caller destroys, or null on failure.
    [[nodiscard]] SDL_Surface* read_light_buffer();

  private:
    SDL_Renderer* renderer_ = nullptr;
    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUShader* shader_ = nullptr;       ///< Resolves the frame (lighting.frag).
    SDL_GPUShader* light_shader_ = nullptr; ///< Stamps one light (light.frag).
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPURenderState* state_ = nullptr;
    SDL_GPURenderState* light_state_ = nullptr;
    SDL_Texture* ramps_ = nullptr;
    SDL_Texture* reverse_ = nullptr;
    /// Sum of this frame's lights. Bound to state_ when that is created, so
    /// it lives as long as the pass and is never recreated.
    SDL_Texture* light_buffer_ = nullptr;
    SDL_Texture* white_ = nullptr; ///< One white pixel: the texture a light square draws.
    int steps_ = 0;                ///< Width of the ramps table.
    int ramps_count_ = 0;          ///< Ramps in one layer of the table.
    int layers_ = 2;               ///< Layers of the ramps table.
    int cool_layer_ = 1;           ///< The layer cool light reads; 0 if there is none.
    int warm_layer_ = 0;           ///< The layer warm light reads; 0 if there is none.

    /// @brief Create a fragment shader from whichever format the device takes.
    SDL_GPUShader* create_shader(const unsigned char* spv, size_t spv_size,
                                 const unsigned char* dxil, size_t dxil_size,
                                 const unsigned char* msl, size_t msl_size, Uint32 samplers,
                                 Uint32 uniform_buffers);

    /// @brief Clear the light buffer and draw the lights into it.
    void draw_light_buffer(const std::vector<Light>& lights);

    /// @brief Load a PNG as a nearest-sampled texture with its bytes unchanged.
    SDL_Texture* load_table(const std::string& path);
};

} // namespace raven

#endif // RAVEN_ENABLE_SHADER_LIGHTING
