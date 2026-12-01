#pragma once

#include "rendering/lighting_pass.hpp"

#include <SDL3/SDL.h>

#include <memory>
#include <string>

namespace raven {

/// @brief SDL window and renderer wrapper with virtual resolution scaling.
///
/// Renders to a low-res target (480x270) then scales to the window size,
/// giving pixel-perfect rendering at any display resolution.
class Renderer {
  public:
    static constexpr int VIRTUAL_WIDTH = 480;  ///< Internal render width in pixels (1920/4).
    static constexpr int VIRTUAL_HEIGHT = 270; ///< Internal render height in pixels (1080/4).

    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    /// @brief Create the SDL window and renderer.
    /// @param title Window title string.
    /// @param window_scale Integer multiplier for the window size (default 2).
    /// @param fullscreen Start in borderless fullscreen.
    /// @param vsync Request vsync; check vsync_enabled() for the result.
    /// @return True on success, false if SDL initialisation failed.
    bool init(const std::string& title, int window_scale = 2, bool fullscreen = false,
              bool vsync = true);

    /// @brief Whether vsync is actually active (the driver may refuse it).
    ///
    /// When false, the caller must limit the frame rate itself or the main
    /// loop busy-spins at uncapped speed.
    /// @return True if presentation is synced to the display.
    [[nodiscard]] bool vsync_enabled() const { return vsync_enabled_; }

    /// @brief Switch between borderless fullscreen and windowed mode.
    /// @param fullscreen True for fullscreen.
    void set_fullscreen(bool fullscreen);

    /// @brief Resize the window to scale x virtual resolution (windowed only).
    /// @param window_scale Integer multiplier, >= 1.
    void set_window_scale(int window_scale);

    /// @brief Enable or disable vsync at runtime.
    ///
    /// Updates vsync_enabled() with the actual result — the driver may
    /// refuse, in which case the game loop's frame limiter takes over.
    /// @param vsync True to request vsync.
    void set_vsync(bool vsync);

    /// @brief Destroy the SDL window, renderer, and render target.
    void shutdown();

    /// @brief Begin a frame by clearing the virtual render target.
    void begin_frame();

    /// @brief End the frame by scaling the virtual target to the window. Does not present.
    void end_frame();

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    /// @brief Light everything drawn so far this frame.
    ///
    /// Call after the world is drawn and before the HUD. What is drawn
    /// afterwards lands on top of the lit frame and is not lit. Does
    /// nothing when the lighting pass is unavailable; if the pass fails
    /// it is given up for the rest of the run and the frame stays as drawn.
    /// @param settings Ambient shift and dither band.
    /// @param lights This frame's lights, in virtual-resolution pixels.
    /// @param passes Times to run the pass. More than one is only for the
    ///        benchmark, which finds the cost of a pass from the difference.
    /// @return True if the frame is now lit.
    bool apply_lighting(const LightingSettings& settings, const std::vector<Light>& lights,
                        int passes = 1);

    /// @brief Whether the lighting pass can light with a set of tables.
    /// @param table_set An index into LIGHTING_TABLE_SETS.
    /// @return True when apply_lighting() has an effect with that set.
    [[nodiscard]] bool lighting_ready(int table_set) const {
        return lighting_.has_tables(table_set);
    }

    /// @brief Whether a set of lighting tables can tint warm light.
    /// @param table_set An index into LIGHTING_TABLE_SETS.
    /// @return True when a LightTint::Warm light colours what it lights.
    [[nodiscard]] bool lighting_has_warm(int table_set) const {
        return lighting_.has_warm_layer(table_set);
    }
#endif

#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    /// @brief Block until the GPU has finished everything submitted so far.
    ///
    /// For the benchmark, so a frame's time includes the GPU's work.
    void wait_for_gpu();

    /// @brief Read back the frame as drawn so far, lit or not.
    ///
    /// For checks that look at what the lighting pass produced.
    /// @return A new surface the caller destroys, or null on failure.
    [[nodiscard]] SDL_Surface* read_frame();

    /// @brief Read back the light buffer of the last apply_lighting().
    /// @return A new surface the caller destroys, or null on failure.
    [[nodiscard]] SDL_Surface* read_light_buffer() { return lighting_.read_light_buffer(); }
#endif

    /// @brief Present the rendered frame. Call after any overlays have drawn.
    void present();

    /// @brief Handle SDL events that affect the renderer (target reset, resize).
    /// @param event The SDL event to inspect.
    void handle_event(const SDL_Event& event);

    /// @brief Get the raw SDL_Renderer pointer for direct draw calls.
    /// @return Pointer to the SDL_Renderer (never null after successful init).
    [[nodiscard]] SDL_Renderer* sdl_renderer() const { return renderer_; }

    /// @brief Get the raw SDL_Window pointer.
    /// @return Pointer to the SDL_Window (never null after successful init).
    [[nodiscard]] SDL_Window* sdl_window() const { return window_; }

    /// @brief Get the virtual render width.
    /// @return VIRTUAL_WIDTH (480).
    [[nodiscard]] int virtual_width() const { return VIRTUAL_WIDTH; }

    /// @brief Get the virtual render height.
    /// @return VIRTUAL_HEIGHT (270).
    [[nodiscard]] int virtual_height() const { return VIRTUAL_HEIGHT; }

  private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* render_target_ = nullptr; ///< Virtual resolution render target.
    bool vsync_enabled_ = false;           ///< True if the driver accepted vsync.
#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    LightingPass lighting_; ///< The lighting shader and its tables (ADR-0028).
    int table_reloads_ = 0; ///< LightingSettings::table_reloads when tables were last read again.
#ifdef RAVEN_ENABLE_LIGHTING_TOOLS
    /// When each set's table.json was written as it was loaded; 0 if it has none.
    std::int64_t tables_modified_[LightingPass::TABLE_SETS] = {};
    int table_watch_frame_ = 0; ///< Frames since the tables' files were last looked at.
#endif
    SDL_Texture* lit_target_ = nullptr;     ///< Receives the lit world; the HUD draws onto it.
    SDL_Texture* current_target_ = nullptr; ///< The target end_frame() presents.
#endif

    /// @brief Destroy and recreate the virtual resolution render target.
    void recreate_target();

    /// @brief Set vsync on a new renderer and create the targets it draws into.
    /// @param vsync Request vsync.
    /// @return False if the virtual resolution target could not be created.
    bool create_targets(bool vsync);

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    /// @brief Build the lighting pass and load every set of tables,
    /// releasing any earlier pass first.
    ///
    /// Leaves the pass unavailable, and the game unlit, when it cannot be built.
    void init_lighting();

    /// @brief Read one set of lighting tables from disk.
    /// @param set An index into LIGHTING_TABLE_SETS.
    /// @return True if the set now holds what is on disk; false leaves it as it was.
    bool load_lighting_tables(int set);
#endif
};

} // namespace raven
