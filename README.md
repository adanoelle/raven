<table width="100%">
<tr>
<td><h1>Raven</h1></td>
<td align="right"><sub>A new game</sub></td>
</tr>
</table>

A pixel art roguelike built with C++20, EnTT ECS, and SDL3. Inspired by Blazing
Beaks.

## Quick Start (NixOS)

```sh
# Enter dev environment
direnv allow   # or: nix develop

# Build and run
just run

# Run tests
just test
```

## Build Commands

| Command        | Description                 |
| -------------- | --------------------------- |
| `just build`   | Debug build                 |
| `just release` | Optimized release build     |
| `just run`     | Build + launch game         |
| `just test`    | Run Catch2 tests            |
| `just asan`    | Build with AddressSanitizer |
| `just fmt`     | Format all source files     |
| `just lint`    | Run clang-tidy              |
| `just clean`   | Remove build directories    |

`just lint-changed` lints only what the branch changes relative to main,
`just export-art` turns the Aseprite sources in `art/` into sprite sheets, and
`just watch` rebuilds and runs on every source change. `just run-lit` builds
and runs with the shader lighting, which is behind the
`RAVEN_ENABLE_SHADER_LIGHTING` option and off by default. `just --list` shows
everything.

### Offline / console builds

CPM fetches EnTT, nlohmann_json, spdlog, LDtkLoader, Dear ImGui, and Catch2
from GitHub at configure time (and SDL3 and SDL3_image when no system package
is found). For an isolated build machine (a console
devkit, an air-gapped CI runner), populate a source cache once while online:

```bash
CPM_SOURCE_CACHE=/path/to/cpm-cache cmake -B build -G Ninja
```

then configure with the same `CPM_SOURCE_CACHE` on the isolated machine; every
package is served from the cache and nothing is downloaded. CI already does
this. `-DRAVEN_PLATFORM_CONSOLE=ON` hides desktop-only display options
(fullscreen, window scale, vsync) from the options menu; `just release` and the
Nix package build with `-DRAVEN_ENABLE_IMGUI=OFF`.

## Controls

| Action  | Keyboard            | Gamepad            |
| ------- | ------------------- | ------------------ |
| Move    | Arrow keys / WASD   | Left stick / D-pad |
| Aim     | Mouse               | Right stick        |
| Shoot   | Z / Left mouse      | RT                 |
| Melee   | C / Right mouse     | RB or X            |
| Dash    | Space               | LB or A            |
| Ability | X                   | LT or B            |
| Pause   | Escape              | Start              |

## Architecture

- **ECS**: EnTT registry with component-based design
- **Fixed timestep**: 120Hz tick rate
- **Virtual resolution**: 480x270 render target (16:9)
- **Top-down twin-stick**: Move and aim independently

See `ARCHITECTURE.md` for full design details.

## Project Structure

```
src/
├── audio/      # Sound effects on SDL3 audio streams
├── core/       # Game loop, clock, input, settings, saves
├── ecs/        # Components + systems
├── rendering/  # SDL3 renderer, sprite sheets, tilemaps, bitmap font
├── scenes/     # Stack-based scene manager and scenes
├── patterns/   # Bullet pattern library (JSON)
├── debug/      # Dear ImGui overlay (off in release builds)
└── platform/   # Optional Steamworks wrapper, console build flag
```

## License

TODO
