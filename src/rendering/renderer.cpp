#include "rendering/renderer.hpp"

#include "core/paths.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <iterator>
#include <string>

namespace {

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
/// Frames between looks at the tables' file for a change.
constexpr int TABLE_WATCH_FRAMES = 30;

/// When the file was last written, or 0 where there is no such file.
SDL_Time modified_time(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) ? info.modify_time : 0;
}
#endif

/// @brief Create the 480x270 texture the game draws into.
SDL_Texture* create_virtual_target(SDL_Renderer* renderer) {
    SDL_Texture* target =
        SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                          raven::Renderer::VIRTUAL_WIDTH, raven::Renderer::VIRTUAL_HEIGHT);
    if (target) {
        SDL_SetTextureScaleMode(target, SDL_SCALEMODE_PIXELART);
    }
    return target;
}

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
/// @brief Create SDL's "gpu" renderer, which the lighting shader needs.
/// @param window The window to draw to.
/// @param hardware_only Refuse a software GPU device.
/// @return The renderer, or null if there is none to be had.
SDL_Renderer* create_gpu_renderer(SDL_Window* window, bool hardware_only) {
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetStringProperty(props, SDL_PROP_RENDERER_CREATE_NAME_STRING, SDL_GPU_RENDERER);
    SDL_SetPointerProperty(props, SDL_PROP_RENDERER_CREATE_WINDOW_POINTER, window);
    SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_CREATE_GPU_SHADERS_SPIRV_BOOLEAN, true);
    SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_CREATE_GPU_SHADERS_DXIL_BOOLEAN, true);
    SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_CREATE_GPU_SHADERS_MSL_BOOLEAN, true);
    SDL_Renderer* renderer = SDL_CreateRendererWithProperties(props);
    SDL_DestroyProperties(props);
    if (!renderer) {
        spdlog::warn("No gpu renderer ({}); shader lighting is off", SDL_GetError());
        return nullptr;
    }
    SDL_GPUDevice* device = SDL_GetGPURendererDevice(renderer);
    const char* name = device ? SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device),
                                                      SDL_PROP_GPU_DEVICE_NAME_STRING, "")
                              : "";
    if (hardware_only && raven::is_software_gpu(name)) {
        // Set SDL_RENDER_DRIVER=gpu to light the game on it all the same
        spdlog::warn("The only GPU device is a software one ('{}'); shader lighting is off", name);
        SDL_DestroyRenderer(renderer);
        return nullptr;
    }
    spdlog::info("Shader lighting uses the GPU device '{}'", name);
    return renderer;
}
#endif

} // namespace

namespace raven {

Renderer::Renderer() = default;

Renderer::~Renderer() {
    shutdown();
}

bool Renderer::init(const std::string& title, int window_scale, bool fullscreen, bool vsync) {
    int win_w = VIRTUAL_WIDTH * window_scale;
    int win_h = VIRTUAL_HEIGHT * window_scale;

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }
    window_ = SDL_CreateWindow(title.c_str(), win_w, win_h, flags);

    if (!window_) {
        spdlog::error("Failed to create window: {}", SDL_GetError());
        return false;
    }

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    // The lighting shader needs SDL's "gpu" renderer. It is used only if
    // lighting then works on it: otherwise the game runs on the renderer
    // a build without lighting uses, and looks and performs as that does.
    const GpuRendererChoice choice = gpu_renderer_choice(SDL_GetHint(SDL_HINT_RENDER_DRIVER));
    if (choice == GpuRendererChoice::Never) {
        spdlog::info("Another render driver was asked for; shader lighting is off");
    } else {
        renderer_ = create_gpu_renderer(window_, choice == GpuRendererChoice::Try);
    }
#endif
    if (!renderer_) {
        renderer_ = SDL_CreateRenderer(window_, nullptr);
    }
    if (!renderer_) {
        spdlog::error("Failed to create renderer: {}", SDL_GetError());
        return false;
    }
    if (!create_targets(vsync)) {
        return false;
    }

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    init_lighting();
    if (choice == GpuRendererChoice::Try && SDL_GetGPURendererDevice(renderer_) &&
        !lighting_.ready()) {
        // Nothing else has made a texture yet, so the renderer can still
        // be exchanged
        spdlog::warn("Lighting does not work on the gpu renderer; using the default renderer");
        lighting_.shutdown();
        SDL_DestroyTexture(lit_target_);
        SDL_DestroyTexture(render_target_);
        lit_target_ = render_target_ = current_target_ = nullptr;
        SDL_DestroyRenderer(renderer_);
        renderer_ = SDL_CreateRenderer(window_, nullptr);
        if (!renderer_) {
            spdlog::error("Failed to create renderer: {}", SDL_GetError());
            return false;
        }
        if (!create_targets(vsync)) {
            return false;
        }
    }
#endif

    // Set logical size for proper scaling on window resize
    SDL_SetRenderLogicalPresentation(renderer_, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    spdlog::info("Renderer initialized: {}x{} virtual, {}x{} window", VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                 win_w, win_h);

    return true;
}

bool Renderer::create_targets(bool vsync) {
    vsync_enabled_ = false;
    if (vsync) {
        if (SDL_SetRenderVSync(renderer_, 1)) {
            vsync_enabled_ = true;
        } else {
            spdlog::warn("VSync unavailable ({}) — the game loop will use a frame limiter",
                         SDL_GetError());
        }
    }

    // Set up virtual resolution render target
    render_target_ = create_virtual_target(renderer_);
    if (!render_target_) {
        spdlog::error("Failed to create render target: {}", SDL_GetError());
        return false;
    }
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    lit_target_ = create_virtual_target(renderer_);
    current_target_ = render_target_;
#endif
    return true;
}

void Renderer::set_fullscreen(bool fullscreen) {
    if (window_ && !SDL_SetWindowFullscreen(window_, fullscreen)) {
        spdlog::warn("Failed to set fullscreen={}: {}", fullscreen, SDL_GetError());
    }
}

void Renderer::set_window_scale(int window_scale) {
    if (!window_ || window_scale < 1) {
        return;
    }
    if (!SDL_SetWindowSize(window_, VIRTUAL_WIDTH * window_scale, VIRTUAL_HEIGHT * window_scale)) {
        spdlog::warn("Failed to resize window: {}", SDL_GetError());
    }
}

void Renderer::set_vsync(bool vsync) {
    if (!renderer_) {
        return;
    }
    if (SDL_SetRenderVSync(renderer_, vsync ? 1 : SDL_RENDERER_VSYNC_DISABLED)) {
        vsync_enabled_ = vsync;
    } else {
        spdlog::warn("Failed to set vsync={}: {}", vsync, SDL_GetError());
        vsync_enabled_ = false;
    }
}

void Renderer::shutdown() {
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    lighting_.shutdown();
    if (lit_target_) {
        SDL_DestroyTexture(lit_target_);
        lit_target_ = nullptr;
    }
    current_target_ = nullptr;
#endif
    if (render_target_) {
        SDL_DestroyTexture(render_target_);
        render_target_ = nullptr;
    }
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
}

void Renderer::handle_event(const SDL_Event& event) {
    if (event.type == SDL_EVENT_RENDER_TARGETS_RESET ||
        event.type == SDL_EVENT_RENDER_DEVICE_RESET) {
        spdlog::warn("Render targets reset — recreating");
        recreate_target();
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
        // The pass owns textures of its own (the light buffer, the tables)
        // and render states that hold them; a reset loses those too.
        init_lighting();
#endif
    } else if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        recreate_target();
    }
}

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
void Renderer::init_lighting() {
    lighting_.shutdown();
    if (!lit_target_ || !lighting_.init(renderer_, VIRTUAL_WIDTH, VIRTUAL_HEIGHT)) {
        return;
    }
    // Every set is loaded now, so a room that asks for another costs
    // nothing when it is entered
    for (int set = 0; set < LightingPass::TABLE_SETS; ++set) {
        load_lighting_tables(set);
    }
    // Having built the pass does not mean it draws: see verify()
    if (!lighting_.verify(render_target_, lit_target_)) {
        spdlog::warn("The lighting pass does not work here; the game runs unlit");
        lighting_.shutdown();
    }
}

bool Renderer::load_lighting_tables(int set) {
    const LightingTableSet& tables = LIGHTING_TABLE_SETS[set];
    const std::string directory = tables.directory;
    tables_modified_[set] = modified_time(paths::asset(directory + "/table.json"));
    return lighting_.load_tables(
        set, paths::asset(directory + "/ramps.png"), paths::asset(directory + "/reverse.png"),
        tables.described ? paths::asset(directory + "/table.json") : std::string{});
}
#endif

void Renderer::recreate_target() {
    if (render_target_) {
        SDL_DestroyTexture(render_target_);
        render_target_ = nullptr;
    }
    render_target_ = create_virtual_target(renderer_);
    if (!render_target_) {
        spdlog::error("Failed to recreate render target: {}", SDL_GetError());
    }
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    if (lit_target_) {
        SDL_DestroyTexture(lit_target_);
    }
    lit_target_ = create_virtual_target(renderer_);
    current_target_ = render_target_;
#endif
}

void Renderer::begin_frame() {
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    current_target_ = render_target_;
#endif
    SDL_SetRenderTarget(renderer_, render_target_);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
}

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
bool Renderer::apply_lighting(const LightingSettings& settings, const std::vector<Light>& lights,
                              int passes) {
    // The debug overlay can ask for the tables to be read again.
    const int set = std::clamp(settings.table_set, 0, LightingPass::TABLE_SETS - 1);
    if (settings.table_reloads != table_reloads_) {
        table_reloads_ = settings.table_reloads;
        load_lighting_tables(set);
    }
    // Tables written again while the game runs (`just lighting-watch`) are
    // picked up without a restart. Pigment writes table.json last.
    if (++table_watch_frame_ >= TABLE_WATCH_FRAMES) {
        table_watch_frame_ = 0;
        for (int watched = 0; watched < LightingPass::TABLE_SETS; ++watched) {
            const std::string directory = LIGHTING_TABLE_SETS[watched].directory;
            const SDL_Time modified = modified_time(paths::asset(directory + "/table.json"));
            if (modified != tables_modified_[watched]) {
                tables_modified_[watched] = modified;
                spdlog::info("Lighting: the '{}' tables changed on disk; reading them again",
                             LIGHTING_TABLE_SETS[watched].id);
                load_lighting_tables(watched);
            }
        }
    }
    if (!lighting_.has_tables(set) || !render_target_ || !lit_target_ ||
        current_target_ != render_target_) {
        return false;
    }
    LightingSettings clamped = settings;
    clamped.table_set = set;
    for (int pass = 0; pass < passes; ++pass) {
        if (!lighting_.apply(render_target_, lit_target_, clamped, lights)) {
            // Keep showing the world as drawn, and stop trying
            spdlog::error("The lighting pass failed ({}); the game runs unlit", SDL_GetError());
            lighting_.shutdown();
            SDL_SetRenderTarget(renderer_, render_target_);
            return false;
        }
    }
    // The rest of the frame (HUD, overlays) draws on top of the lit world.
    current_target_ = lit_target_;
    SDL_SetRenderTarget(renderer_, lit_target_);
    return true;
}
#endif

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
void Renderer::wait_for_gpu() {
    if (SDL_GPUDevice* device = SDL_GetGPURendererDevice(renderer_)) {
        SDL_WaitForGPUIdle(device);
    }
}
#endif

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
SDL_Surface* Renderer::read_frame() {
    SDL_Texture* frame = current_target_ ? current_target_ : render_target_;
    SDL_SetRenderTarget(renderer_, frame);
    return SDL_RenderReadPixels(renderer_, nullptr);
}
#endif

void Renderer::end_frame() {
    SDL_SetRenderTarget(renderer_, nullptr);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    SDL_Texture* frame = current_target_ ? current_target_ : render_target_;
#else
    SDL_Texture* frame = render_target_;
#endif
    if (frame) {
        SDL_RenderTexture(renderer_, frame, nullptr, nullptr);
    }
}

void Renderer::present() {
    SDL_RenderPresent(renderer_);
}

} // namespace raven
