# Rendering Pipeline

Raven renders to a 480x270 virtual resolution target and scales it to the window
using SDL3's logical presentation system. Sprites are drawn from texture
atlases, sorted by layer, with float-precision positioning for smooth
interpolated movement.

Key files: `src/rendering/renderer.hpp`, `src/rendering/renderer.cpp`,
`src/rendering/sprite_sheet.hpp`, `src/rendering/sprite_sheet.cpp`,
`src/ecs/systems/render_system.cpp`.

> **Shader lighting is built, behind a flag.**
> [ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md) adds a
> light buffer and a shader pass that lights the tiles before sprites are
> drawn, on SDL's `gpu` renderer. It is in `main` behind the build flag
> `RAVEN_ENABLE_SHADER_LIGHTING`, off by default until that record is
> accepted. Most of this page describes the pipeline with the flag off;
> [Shader Lighting](#shader-lighting) below describes what the flag adds.

---

## Virtual Resolution and Logical Presentation

The game renders at a fixed 480x270 internal resolution (1920/4 x 1080/4),
regardless of the actual window size. This is configured in `Renderer::init()`:

1. A window is created at `480 * scale` x `270 * scale` (default scale = 2).
2. A render target texture is created at the virtual resolution:
   ```cpp
   render_target_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA8888,
                                      SDL_TEXTUREACCESS_TARGET,
                                      VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
   ```
3. The render target is assigned the pixel-art scale mode:
   ```cpp
   SDL_SetTextureScaleMode(render_target_, SDL_SCALEMODE_PIXELART);
   ```
4. SDL's logical presentation system handles the scaling:
   ```cpp
   SDL_SetRenderLogicalPresentation(renderer_, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                                    SDL_LOGICAL_PRESENTATION_LETTERBOX);
   ```

Letterbox mode preserves the 16:9 aspect ratio and adds black bars if the window
proportions differ. The game content is always rendered at exactly 480x270
pixels, then scaled up by the presentation layer.

---

## Pixel-Art Scale Mode

SDL3 introduces `SDL_SCALEMODE_PIXELART`, a per-texture scale mode designed for
pixel art. It ensures clean integer-multiple upscaling without blurring or
sub-pixel artifacts.

This mode is applied in two places:

- **Render target** — `Renderer::init()` and `Renderer::recreate_target()` set
  it on the virtual resolution texture (`renderer.cpp:42,89`).
- **Sprite sheet textures** — `SpriteSheet::load()` sets it on every loaded
  sprite atlas (`sprite_sheet.cpp:33`).

In SDL2, the equivalent was a global hint (`SDL_HINT_RENDER_SCALE_QUALITY "0"`)
that applied nearest-neighbour filtering to all textures. The SDL3 per-texture
approach gives explicit control — if future UI elements or particle textures
need bilinear filtering, they can use `SDL_SCALEMODE_LINEAR` without affecting
sprite art.

---

## Float-Precision Rendering with SDL_FRect

All draw calls use `SDL_FRect` (float rectangles) instead of SDL2's integer
`SDL_Rect`. This matters for the render system's interpolation.

The fixed timestep runs at 120 Hz. Between ticks, the render system interpolates
entity positions:

```cpp
render_x = prev.x + (tf.x - prev.x) * interpolation_alpha;
render_y = prev.y + (tf.y - prev.y) * interpolation_alpha;
```

With SDL2's integer rects, these sub-pixel positions were truncated to whole
pixels, causing occasional 1px jitter on slow-moving entities. Float rects
preserve the fractional position all the way to the GPU, producing smooth motion
at any speed.

The sprite sheet draw function constructs float rects for both source and
destination (`sprite_sheet.cpp:49-53`):

```cpp
SDL_FRect src{static_cast<float>(frame_x * frame_w_),
              static_cast<float>(frame_y * frame_h_),
              static_cast<float>(frame_w_), static_cast<float>(frame_h_)};

SDL_FRect dst{static_cast<float>(dest_x), static_cast<float>(dest_y),
              static_cast<float>(frame_w_), static_cast<float>(frame_h_)};
```

---

## Render Target Lifecycle

The virtual resolution render target is an `SDL_Texture` with
`SDL_TEXTUREACCESS_TARGET`. Its lifecycle:

1. **Creation** — During `Renderer::init()`, after the SDL renderer is created.
2. **Begin frame** — `Renderer::begin_frame()` sets the render target as active
   and clears it to black. All game drawing (sprites, tiles, HUD) goes to this
   texture.
3. **End frame** — `Renderer::end_frame()` switches back to the default render
   target (the window), clears it, and draws the virtual resolution texture
   full-screen via `SDL_RenderTexture`. The logical presentation system handles
   scaling and letterboxing.
4. **Present** — `Renderer::present()` calls `SDL_RenderPresent` to flip the
   backbuffer to the display. The ImGui debug overlay draws between end_frame
   and present (directly to the window, at window resolution).
5. **Recreation** — If SDL fires `SDL_EVENT_RENDER_TARGETS_RESET`,
   `SDL_EVENT_RENDER_DEVICE_RESET`, or `SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED`,
   the renderer destroys and recreates the target texture, re-applying
   `SDL_SCALEMODE_PIXELART`.

---

## Layer-Sorted Sprite Drawing

The render system (`src/ecs/systems/render_system.cpp`) draws all entities with
`Transform2D` and `Sprite` components. The process each frame:

1. **Collect** — Iterate all `(Transform2D, Sprite)` entities. Interpolate
   position if `PreviousTransform` is present. Look up the `SpriteSheet` by
   its interned `StringId`. If not found, draw a coloured placeholder rectangle.
2. **Sort** — Sort collected entries by `Sprite::layer` (ascending). Lower
   layers draw first, higher layers draw on top. Within a layer, entries
   sort by y, so sprites lower on the screen draw on top.
3. **Draw** — Iterate sorted entries and call `SpriteSheet::draw()` for each.
   Sprites are centred on the entity position (offset by half frame size).

Layers in use:

| Layer | Usage                                |
| ----- | ------------------------------------ |
| 1     | Room exits                           |
| 5     | Bullets, weapon pickups, stabilizers |
| 10    | Player and enemies                   |

The tilemap and the HUD are not sprites: `GameScene::render` draws the
tilemap before `render_sprites` and the HUD after it.

The sort uses a persistent scratch buffer stored in the EnTT registry context,
avoiding per-frame allocation.

---

## Horizontal Flip

When `Sprite::flip_x` is true, the sprite is drawn mirrored via the
`SDL_FlipMode` enum:

```cpp
SDL_FlipMode flip = flip_x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
SDL_RenderTextureRotated(renderer, texture_, &src, &dst, 0.0, nullptr, flip);
```

All art faces right by convention; the engine mirrors for leftward movement.

---

## Bitmap Font Text

UI text (menus, prompts, the HUD score) renders through `BitmapFont`
(`src/rendering/bitmap_font.hpp/.cpp`) — a monospace glyph atlas rather than a
TTF rasteriser (see
[ADR-0018](../decisions/0018-bitmap-font-text.md) for the rationale).

The atlas (`assets/fonts/font.png`) holds printable ASCII 32–126 in a
16-column, row-major grid of identical cells — currently 6x8 pixels: a 5x7
glyph plus 1px spacing. `tools/gen_font.py` generates it from hand-defined
ASCII-art glyph shapes; regenerate after editing shapes, or replace the PNG
with hand-drawn art. The grid layout is the only contract between the asset
and the code.

Glyph lookup is pure arithmetic — no per-glyph metrics:

```cpp
int idx = font_glyph_index(c);              // c - 32, or -1 if unprintable
SDL_FRect src{(idx % COLUMNS) * glyph_w_,   // atlas column
              (idx / COLUMNS) * glyph_h_,   // atlas row
              glyph_w_, glyph_h_};
```

Glyphs are stored white; `draw()` tints per call with
`SDL_SetTextureColorMod` / `SDL_SetTextureAlphaMod`, so one texture serves
every text colour. Scaling is integer-only (`scale` parameter) to preserve
pixel crispness, and the atlas texture uses `SDL_SCALEMODE_PIXELART` like
every other sprite. Characters outside the atlas draw `?`; an unloaded font
draws nothing — the same graceful degradation as missing sprite sheets.

`Game` owns the font (loaded from the `font` section of
`assets/data/config.json`) and exposes it via `game.font()`. Scenes use
`draw_centered()` for menu text; the HUD right-aligns the score with
`measure()`.

---

## Shader Lighting

Built with `-DRAVEN_ENABLE_SHADER_LIGHTING=ON` (`just run-lit`). The decision
and its reasons are in
[ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md); this is
where the code is.

| File | What it holds |
| --- | --- |
| `src/rendering/lighting.hpp` | Plain data, built with or without the flag: `LightingSettings`, `Light`, the list of table sets, and how a level's fields set them |
| `src/rendering/lighting_tables.{hpp,cpp}` | `read_table_layout()`: checks a set of lookup tables before the shader may read them |
| `src/rendering/lighting_pass.{hpp,cpp}` | `LightingPass`: the two shaders, the light buffer, and one render state per table set |
| `src/rendering/shaders/` | The HLSL sources and the compiled headers (`just shaders`) |
| `src/ecs/systems/light_system.{hpp,cpp}` | `gather_lights()`: this frame's lights from fires, players and bullets |

**A lit frame.** `GameScene::render()` draws the tilemap into the virtual
target, then calls `Renderer::apply_lighting()`. That stamps each light into
a light buffer the size of the frame and draws the virtual target into a
second target (`lit_target_`) through the lighting shader, which finds each
pixel's ramp from its colour and moves it along the ramp by the ambient
level plus the light there. Sprites and the HUD are then drawn on top of the
lit target, so players, enemies and bullets keep their drawn colours.
`end_frame()` presents whichever target the frame ended on.

**Tables.** A set of lookup tables is a directory under
`assets/data/lighting/` holding `ramps.png`, `reverse.png` and, when Pigment
wrote them, `table.json`. Every set is loaded once at start-up. A level picks
its set and its ambient level with two fields on the level in LDtk
([Tilemaps](tilemaps.md#level-fields)).

**When the game runs unlit.** A build with the flag on still draws the frame
exactly as a build without it when lighting cannot run well:

- SDL's `gpu` renderer cannot be created, or the only GPU device is a
  software one (`is_software_gpu()` in `lighting.hpp`).
- Another render driver was asked for with `SDL_RENDER_DRIVER`. Asking for
  `gpu` by name insists on lighting, which is how CI checks it.
- The pass was built but draws nothing. It is run once at start-up and read
  back (`LightingPass::verify()`); if that fails the game goes back to the
  default renderer.
- A table set cannot be used; its rooms run unlit.
- A draw fails during play; the pass is given up for the rest of the run.

**Development tools** are behind a second flag,
`RAVEN_ENABLE_LIGHTING_TOOLS` (on for Debug, off for Release):
`--check-lighting`, `--bench-lighting`, tables and mockups read again when
their files change, and the `RAVEN_START_ROOM`, `RAVEN_MOCKUP` and
`RAVEN_LIGHTING_TABLES` environment variables.

---

## Future: Post-Processing

The lighting pass above is the only use of fragment shaders so far. The same
`gpu` renderer opens a path for post-processing effects, none of them built:

- **Bloom / glow** — Apply a blur + additive composite pass to bright pixels.
  The concussion shot VFX ([ADR-0012](../decisions/0012-concussion-shot-vfx.md))
  plans additive blending for glow and is itself not built yet; a shader
  could add real bloom.
- **CRT scanline filter** — A fragment shader simulating scanlines, slight
  barrel distortion, and colour fringing. Popular for retro pixel-art
  aesthetics.
- **Screen-space effects** — Vignette, colour grading, chromatic aberration.

Each would be one more pass over the 480x270 target before it is presented,
as the lighting pass is.

See [ADR-0013](../decisions/0013-sdl3-migration.md) for the full migration
rationale.
