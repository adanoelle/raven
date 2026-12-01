#pragma once

#ifdef RAVEN_ENABLE_SHADER_LIGHTING

#include "rendering/lighting.hpp"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace raven {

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
    static constexpr int MAX_LEVEL = MAX_LIGHT_LEVEL; ///< Most light one pixel can hold.

    /// @brief Create the shader, load the lookup tables and build the render state.
    /// @param renderer The SDL renderer; must be the "gpu" renderer.
    /// @param ramps_path PNG of the ramps, one row per ramp.
    /// @param reverse_path PNG mapping colour to ramp and step.
    /// @param description_path JSON written beside the tables by `pigment
    ///        table`, which names the layers of the ramps. Empty for
    ///        tables without one, which are taken to have two layers: as
    ///        drawn, and under the cool light.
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

    /// @brief Make a nearest-sampled texture holding a table's bytes unchanged.
    SDL_Texture* create_table_texture(SDL_Surface* table);
};

} // namespace raven

#endif // RAVEN_ENABLE_SHADER_LIGHTING
