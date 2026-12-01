#pragma once

#ifdef RAVEN_ENABLE_SHADER_LIGHTING

#include "rendering/lighting.hpp"
#include "rendering/lighting_tables.hpp"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace raven {

/// @brief Resolves the drawn world through the lighting shader.
///
/// Behind RAVEN_ENABLE_SHADER_LIGHTING. It needs SDL's "gpu" renderer;
/// without one, init() fails and the game draws as it always has.
///
/// Lights are drawn as squares into a light buffer the size of the frame,
/// and the lighting shader reads the sum at each pixel. The cost of a light
/// is its area, and there is no limit on their number.
///
/// The pass holds every set of lookup tables at once, so a room that asks
/// for another set costs nothing when it is entered.
class LightingPass {
  public:
    static constexpr int MAX_LEVEL = MAX_LIGHT_LEVEL; ///< Most light one pixel can hold.
    /// How many sets of tables the pass holds: one for each of LIGHTING_TABLE_SETS.
    static constexpr int TABLE_SETS =
        static_cast<int>(sizeof(LIGHTING_TABLE_SETS) / sizeof(LIGHTING_TABLE_SETS[0]));

    /// @brief Create the shaders and the light buffer. Loads no tables.
    /// @param renderer The SDL renderer; must be the "gpu" renderer.
    /// @param width Width of the frames apply() will be given, in pixels.
    /// @param height Height of those frames.
    /// @return True when the pass is ready to be given tables.
    bool init(SDL_Renderer* renderer, int width, int height);

    /// @brief Load one set of lookup tables, in place of any loaded before.
    ///
    /// Tables that cannot be used are refused with the reason logged, and
    /// the set keeps the tables it had.
    /// @param set Which set these are: an index into LIGHTING_TABLE_SETS.
    /// @param ramps_path PNG of the ramps, one row per ramp.
    /// @param reverse_path PNG mapping colour to ramp and step.
    /// @param description_path JSON written beside the tables by `pigment
    ///        table`, which names the layers of the ramps. Empty for
    ///        tables without one, which are taken to have two layers: as
    ///        drawn, and under the cool light.
    /// @return True if the set now holds these tables.
    bool load_tables(int set, const std::string& ramps_path, const std::string& reverse_path,
                     const std::string& description_path);

    /// @brief Release everything init() and load_tables() created.
    void shutdown();

    /// @brief Whether init() succeeded.
    /// @return True if the pass can light with any set whose tables loaded.
    [[nodiscard]] bool ready() const { return light_state_ != nullptr; }

    /// @brief Whether a set's tables are loaded.
    /// @param set An index into LIGHTING_TABLE_SETS.
    /// @return True if apply() will light with that set.
    [[nodiscard]] bool has_tables(int set) const {
        return ready() && set >= 0 && set < TABLE_SETS && tables_[set].state != nullptr;
    }

    /// @brief Whether a set's tables have a layer for warm light.
    /// @param set An index into LIGHTING_TABLE_SETS.
    /// @return True if a LightTint::Warm light tints what it lights.
    [[nodiscard]] bool has_warm_layer(int set) const {
        return has_tables(set) && tables_[set].layout.warm_layer > 0;
    }

    /// @brief Draw `source` into `target` through the lighting shader.
    /// @param source The world as drawn, in colour.
    /// @param target The render target that receives the lit frame.
    /// @param settings Table set, ambient shift, dither band, light ceiling and tint.
    /// @param lights This frame's lights; any number.
    /// @return True if the lit frame was drawn. False when the tables of
    ///         settings.table_set are not loaded or SDL refused a step;
    ///         `target` is then not to be shown.
    [[nodiscard]] bool apply(SDL_Texture* source, SDL_Texture* target,
                             const LightingSettings& settings, const std::vector<Light>& lights);

    /// @brief Run the pass once and read back whether it drew anything.
    ///
    /// SDL builds the pipeline for a shader when it is first drawn with,
    /// and skips the draw without a word if that fails. Creating the pass
    /// succeeding therefore does not mean it draws; this finds out, so a
    /// machine where it does not gets the unlit game and not a blank one.
    /// Both textures are drawn over.
    /// @param source A render target the size of the frame.
    /// @param target Another, of the format lit frames are drawn into.
    /// @return True if both the lights and the lit frame reached their targets.
    [[nodiscard]] bool verify(SDL_Texture* source, SDL_Texture* target);

#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    /// @brief Read back the light buffer as apply() last drew it.
    ///
    /// For checks: red is the light at each pixel in sixteenths of a step,
    /// green the cool part of it and blue the warm part.
    /// @return A new surface the caller destroys, or null on failure.
    [[nodiscard]] SDL_Surface* read_light_buffer();
#endif

  private:
    /// @brief One set of lookup tables and the render state that binds them.
    struct Tables {
        SDL_Texture* ramps = nullptr;
        SDL_Texture* reverse = nullptr;
        SDL_GPURenderState* state = nullptr; ///< Null until the set is loaded.
        TableLayout layout;
    };

    SDL_Renderer* renderer_ = nullptr;
    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUShader* shader_ = nullptr;       ///< Resolves the frame (lighting.frag).
    SDL_GPUShader* light_shader_ = nullptr; ///< Stamps one light (light.frag).
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPURenderState* light_state_ = nullptr;
    /// Sum of this frame's lights. Bound to every set's render state when
    /// that is created, so it lives as long as the pass and is never recreated.
    SDL_Texture* light_buffer_ = nullptr;
    SDL_Texture* white_ = nullptr; ///< One white pixel: the texture a light square draws.
    Tables tables_[TABLE_SETS];    ///< By index into LIGHTING_TABLE_SETS.

    /// @brief Create a fragment shader from whichever format the device takes.
    SDL_GPUShader* create_shader(const unsigned char* spv, size_t spv_size,
                                 const unsigned char* dxil, size_t dxil_size,
                                 const unsigned char* msl, size_t msl_size, Uint32 samplers,
                                 Uint32 uniform_buffers);

    /// @brief Clear the light buffer and draw the lights into it.
    /// @return False if SDL refused a step.
    [[nodiscard]] bool draw_light_buffer(const std::vector<Light>& lights);

    /// @brief Make a nearest-sampled texture holding a table's bytes unchanged.
    SDL_Texture* create_table_texture(SDL_Surface* table);

    /// @brief Release one set's textures and render state.
    void release(Tables& tables);
};

} // namespace raven

#endif // RAVEN_ENABLE_SHADER_LIGHTING
