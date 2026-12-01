#ifdef RAVEN_ENABLE_SHADER_LIGHTING

#include "rendering/lighting_pass.hpp"

#include "core/fs.hpp"
#include "rendering/lighting_tables.hpp"
#include "rendering/shaders/light.frag.dxil.h"
#include "rendering/shaders/light.frag.msl.h"
#include "rendering/shaders/light.frag.spv.h"
#include "rendering/shaders/lighting.frag.dxil.h"
#include "rendering/shaders/lighting.frag.msl.h"
#include "rendering/shaders/lighting.frag.spv.h"

#include <SDL3_image/SDL_image.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <optional>
#include <string>

namespace {

/// @brief Load a PNG as an RGBA surface with its bytes unchanged.
/// @return A surface the caller destroys, or null with the failure logged.
SDL_Surface* load_table(const std::string& path) {
    SDL_Surface* loaded = IMG_Load(path.c_str());
    if (!loaded) {
        spdlog::error("Lighting: failed to load '{}': {}", path, SDL_GetError());
        return nullptr;
    }
    SDL_Surface* rgba = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if (!rgba) {
        spdlog::error("Lighting: failed to convert '{}': {}", path, SDL_GetError());
    }
    return rgba;
}

/// Matches the cbuffer in lighting.frag.hlsl.
struct Uniforms {
    float frame[4]; // target w, target h, ambient shift, step count
    float extra[4]; // x: dither band, y: cool layer, z: warm layer, w: light ceiling
    float tint[4];  // x: ramps in one layer, y: cool light for a full tint, z: warm
};

} // namespace

namespace raven {

SDL_Texture* LightingPass::create_table_texture(SDL_Surface* table) {
    SDL_Texture* texture = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32,
                                             SDL_TEXTUREACCESS_STATIC, table->w, table->h);
    if (!texture) {
        return nullptr;
    }
    if (!SDL_UpdateTexture(texture, nullptr, table->pixels, table->pitch) ||
        !SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST)) {
        SDL_DestroyTexture(texture);
        return nullptr;
    }
    return texture;
}

SDL_GPUShader* LightingPass::create_shader(const unsigned char* spv, size_t spv_size,
                                           const unsigned char* dxil, size_t dxil_size,
                                           const unsigned char* msl, size_t msl_size,
                                           Uint32 samplers, Uint32 uniform_buffers) {
    SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(device_);
    SDL_GPUShaderCreateInfo info{};
    if (formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        info.format = SDL_GPU_SHADERFORMAT_SPIRV;
        info.entrypoint = "main";
        info.code = spv;
        info.code_size = spv_size;
    } else if (formats & SDL_GPU_SHADERFORMAT_DXIL) {
        info.format = SDL_GPU_SHADERFORMAT_DXIL;
        info.entrypoint = "main";
        info.code = dxil;
        info.code_size = dxil_size;
    } else if (formats & SDL_GPU_SHADERFORMAT_MSL) {
        info.format = SDL_GPU_SHADERFORMAT_MSL;
        info.entrypoint = "main0"; // what shadercross names it in MSL
        info.code = msl;
        info.code_size = msl_size;
    } else {
        spdlog::warn("Lighting: the GPU device takes none of SPIR-V, DXIL, MSL");
        return nullptr;
    }
    info.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = samplers;
    info.num_uniform_buffers = uniform_buffers;
    SDL_GPUShader* shader = SDL_CreateGPUShader(device_, &info);
    if (!shader) {
        spdlog::error("Lighting: SDL_CreateGPUShader: {}", SDL_GetError());
    }
    return shader;
}

bool LightingPass::init(SDL_Renderer* renderer, int width, int height) {
    shutdown();
    renderer_ = renderer;
    device_ = SDL_GetGPURendererDevice(renderer);
    if (!device_) {
        spdlog::warn("Lighting: renderer '{}' is not the gpu renderer; lighting is off",
                     SDL_GetRendererName(renderer));
        return false;
    }

    // Samplers: the drawn frame, the reverse table, the ramps, the light buffer
    shader_ = create_shader(lighting_frag_spv, sizeof(lighting_frag_spv), lighting_frag_dxil,
                            sizeof(lighting_frag_dxil), lighting_frag_msl,
                            sizeof(lighting_frag_msl), 4, 1);
    light_shader_ =
        create_shader(light_frag_spv, sizeof(light_frag_spv), light_frag_dxil,
                      sizeof(light_frag_dxil), light_frag_msl, sizeof(light_frag_msl), 1, 0);
    if (!shader_ || !light_shader_) {
        shutdown();
        return false;
    }

    light_buffer_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                                      width, height);
    white_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 1, 1);
    const Uint32 white_pixel = 0xFFFFFFFF;
    if (!light_buffer_ || !white_ ||
        !SDL_UpdateTexture(white_, nullptr, &white_pixel, sizeof(white_pixel)) ||
        !SDL_SetTextureScaleMode(white_, SDL_SCALEMODE_NEAREST) ||
        !SDL_SetTextureBlendMode(white_, SDL_BLENDMODE_ADD) || // lights sum in the buffer
        !SDL_SetTextureScaleMode(light_buffer_, SDL_SCALEMODE_NEAREST)) {
        spdlog::error("Lighting: could not set up the light buffer: {}", SDL_GetError());
        shutdown();
        return false;
    }

    SDL_GPUSamplerCreateInfo sampler_info{};
    sampler_info.min_filter = SDL_GPU_FILTER_NEAREST;
    sampler_info.mag_filter = SDL_GPU_FILTER_NEAREST;
    sampler_info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler_info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_ = SDL_CreateGPUSampler(device_, &sampler_info);
    SDL_GPURenderStateCreateInfo light_info{};
    light_info.fragment_shader = light_shader_;
    light_state_ = sampler_ ? SDL_CreateGPURenderState(renderer_, &light_info) : nullptr;
    if (!light_state_) {
        spdlog::error("Lighting: could not create the sampler or the lights' render state: {}",
                      SDL_GetError());
        shutdown();
        return false;
    }
    spdlog::info("Lighting pass ready on GPU driver '{}'", SDL_GetGPUDeviceDriver(device_));
    return true;
}

bool LightingPass::load_tables(int set, const std::string& ramps_path,
                               const std::string& reverse_path,
                               const std::string& description_path) {
    if (!ready() || set < 0 || set >= TABLE_SETS) {
        return false;
    }
    // The tables are checked before the shader is let near them: it
    // reads them by position and trusts what it finds
    std::optional<std::string> description;
    if (!description_path.empty()) {
        description = fs::read_text(description_path);
        if (!description) {
            spdlog::error("Lighting: could not read '{}'", description_path);
            return false;
        }
    }
    SDL_Surface* ramps = load_table(ramps_path);
    SDL_Surface* reverse = load_table(reverse_path);
    std::string problem;
    const auto layout =
        read_table_layout(ramps, reverse, description ? &*description : nullptr, problem);
    Tables loaded;
    if (layout) {
        loaded.layout = *layout;
        loaded.ramps = create_table_texture(ramps);
        loaded.reverse = create_table_texture(reverse);
    } else {
        spdlog::error("Lighting: the tables '{}' and '{}' cannot be used: {}", ramps_path,
                      reverse_path, problem);
    }
    SDL_DestroySurface(ramps);
    SDL_DestroySurface(reverse);
    if (!layout) {
        return false;
    }

    auto gpu_texture = [](SDL_Texture* texture) {
        return texture ? static_cast<SDL_GPUTexture*>(
                             SDL_GetPointerProperty(SDL_GetTextureProperties(texture),
                                                    SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr))
                       : nullptr;
    };
    SDL_GPUTextureSamplerBinding bindings[3] = {{gpu_texture(loaded.reverse), sampler_},
                                                {gpu_texture(loaded.ramps), sampler_},
                                                {gpu_texture(light_buffer_), sampler_}};
    if (bindings[0].texture && bindings[1].texture && bindings[2].texture) {
        SDL_GPURenderStateCreateInfo state_info{};
        state_info.fragment_shader = shader_;
        state_info.num_sampler_bindings = 3;
        state_info.sampler_bindings = bindings;
        loaded.state = SDL_CreateGPURenderState(renderer_, &state_info);
    }
    if (!loaded.state) {
        spdlog::error("Lighting: could not bind the tables '{}' and '{}': {}", ramps_path,
                      reverse_path, SDL_GetError());
        release(loaded);
        return false;
    }
    // Only now do the set's last tables go
    release(tables_[set]);
    tables_[set] = loaded;
    spdlog::info("Lighting tables '{}': {} ramps of {} steps in {} layer(s); cool light reads "
                 "layer {}, warm light layer {} (0 is none)",
                 ramps_path, layout->ramps, layout->steps, layout->layers, layout->cool_layer,
                 layout->warm_layer);
    return true;
}

void LightingPass::release(Tables& tables) {
    if (tables.state) {
        SDL_DestroyGPURenderState(tables.state);
    }
    if (tables.ramps) {
        SDL_DestroyTexture(tables.ramps);
    }
    if (tables.reverse) {
        SDL_DestroyTexture(tables.reverse);
    }
    tables = Tables{};
}

void LightingPass::shutdown() {
    for (Tables& tables : tables_) {
        release(tables);
    }
    if (light_state_) {
        SDL_DestroyGPURenderState(light_state_);
        light_state_ = nullptr;
    }
    if (sampler_) {
        SDL_ReleaseGPUSampler(device_, sampler_);
        sampler_ = nullptr;
    }
    for (SDL_GPUShader** shader : {&shader_, &light_shader_}) {
        if (*shader) {
            SDL_ReleaseGPUShader(device_, *shader);
            *shader = nullptr;
        }
    }
    for (SDL_Texture** texture : {&light_buffer_, &white_}) {
        if (*texture) {
            SDL_DestroyTexture(*texture);
            *texture = nullptr;
        }
    }
}

bool LightingPass::draw_light_buffer(const std::vector<Light>& lights) {
    bool drawn = SDL_SetRenderTarget(renderer_, light_buffer_) &&
                 SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255) && SDL_RenderClear(renderer_) &&
                 SDL_SetGPURenderState(renderer_, light_state_);
    const auto width = static_cast<float>(light_buffer_->w);
    const auto height = static_cast<float>(light_buffer_->h);
    for (const Light& light : lights) {
        if (!drawn) {
            break;
        }
        if (light.radius <= 0.f || light.level <= 0) {
            continue;
        }
        // Position and reach keep their fractions, so a light that moves
        // or breathes slowly changes a few pixels at a time
        const float reach = light.radius;
        const float x = light.x;
        const float y = light.y;
        if (x + reach <= 0.f || y + reach <= 0.f || x - reach >= width || y - reach >= height) {
            continue; // wholly off the frame
        }
        // Red carries the strength; green the part of it that is cool
        // light, blue the part that is warm
        const float strength = static_cast<float>(std::min(light.level, MAX_LEVEL)) / 255.f;
        const SDL_FRect square{x - reach, y - reach, 2.f * reach, 2.f * reach};
        drawn = SDL_SetTextureColorModFloat(white_, strength,
                                            light.tint == LightTint::Cool ? strength : 0.f,
                                            light.tint == LightTint::Warm ? strength : 0.f) &&
                SDL_RenderTexture(renderer_, white_, nullptr, &square);
    }
    // Whatever happened, later drawing must not go through the lights' shader
    return SDL_SetGPURenderState(renderer_, nullptr) && drawn;
}

#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
SDL_Surface* LightingPass::read_light_buffer() {
    if (!light_buffer_) {
        return nullptr;
    }
    SDL_Texture* previous = SDL_GetRenderTarget(renderer_);
    SDL_SetRenderTarget(renderer_, light_buffer_);
    SDL_Surface* read = SDL_RenderReadPixels(renderer_, nullptr);
    SDL_SetRenderTarget(renderer_, previous);
    return read;
}

#endif

bool LightingPass::apply(SDL_Texture* source, SDL_Texture* target, const LightingSettings& settings,
                         const std::vector<Light>& lights) {
    if (!has_tables(settings.table_set)) {
        return false;
    }
    const Tables& tables = tables_[settings.table_set];
    if (!draw_light_buffer(lights)) {
        return false;
    }
    Uniforms u{};
    u.frame[0] = static_cast<float>(source->w);
    u.frame[1] = static_cast<float>(source->h);
    u.frame[2] = static_cast<float>(settings.ambient);
    u.frame[3] = static_cast<float>(tables.layout.steps);
    u.extra[0] = static_cast<float>(std::clamp(settings.dither_band, 0, 8));
    u.extra[3] = static_cast<float>(std::clamp(settings.light_ceiling, 0, MAX_LEVEL));
    u.tint[0] = static_cast<float>(tables.layout.ramps);
    // A coloured light whose layer the tables lack only brightens
    u.extra[1] = static_cast<float>(tables.layout.cool_layer);
    u.extra[2] = static_cast<float>(tables.layout.warm_layer);
    u.tint[1] = static_cast<float>(std::max(settings.cool_full, 0));
    u.tint[2] = static_cast<float>(std::max(settings.warm_full, 0));

    const bool drawn = SDL_SetGPURenderStateFragmentUniforms(tables.state, 0, &u, sizeof(u)) &&
                       SDL_SetRenderTarget(renderer_, target) &&
                       SDL_SetGPURenderState(renderer_, tables.state) &&
                       SDL_RenderTexture(renderer_, source, nullptr, nullptr);
    // Whatever happened, later drawing must not go through the lighting shader
    return SDL_SetGPURenderState(renderer_, nullptr) && drawn;
}

bool LightingPass::verify(SDL_Texture* source, SDL_Texture* target) {
    int set = 0;
    while (set < TABLE_SETS && !has_tables(set)) {
        ++set;
    }
    if (set == TABLE_SETS || !source || !target) {
        return false;
    }
    // A black frame lit by nothing comes out black, whatever the tables
    // hold; the target starts as a colour that is not black. One light in
    // the middle must show in the light buffer.
    const SDL_Rect corner{0, 0, 1, 1};
    const SDL_Rect middle{light_buffer_->w / 2, light_buffer_->h / 2, 1, 1};
    LightingSettings settings;
    settings.table_set = set;
    settings.ambient = 0;
    const std::vector<Light> lights = {{static_cast<float>(middle.x) + 0.5f,
                                        static_cast<float>(middle.y) + 0.5f, 4.f, MAX_LEVEL,
                                        LightTint::None}};
    SDL_Texture* previous = SDL_GetRenderTarget(renderer_);
    bool works = SDL_SetRenderTarget(renderer_, target) &&
                 SDL_SetRenderDrawColor(renderer_, 255, 0, 255, 255) &&
                 SDL_RenderClear(renderer_) && SDL_SetRenderTarget(renderer_, source) &&
                 SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255) && SDL_RenderClear(renderer_) &&
                 apply(source, target, settings, lights);

    /// The red of one pixel of the current render target, or -1.
    const auto red_at = [this](const SDL_Rect& where) {
        int red = -1;
        if (SDL_Surface* read = SDL_RenderReadPixels(renderer_, &where)) {
            Uint8 g = 0;
            Uint8 b = 0;
            Uint8 r = 0;
            if (SDL_ReadSurfacePixel(read, 0, 0, &r, &g, &b, nullptr)) {
                red = r;
            }
            SDL_DestroySurface(read);
        }
        return red;
    };
    if (works) {
        // apply() leaves the lit frame as the render target
        const int frame_red = red_at(corner);
        SDL_SetRenderTarget(renderer_, light_buffer_);
        const int light_red = red_at(middle);
        if (frame_red != 0) {
            spdlog::error("Lighting: the lighting shader drew nothing (read {} where it should "
                          "have drawn 0)",
                          frame_red);
            works = false;
        }
        if (light_red <= 0) {
            spdlog::error("Lighting: the lights' shader drew nothing into the light buffer");
            works = false;
        }
    } else {
        spdlog::error("Lighting: the pass could not be run: {}", SDL_GetError());
    }
    SDL_SetRenderTarget(renderer_, previous);
    return works;
}

} // namespace raven

#endif // RAVEN_ENABLE_SHADER_LIGHTING
