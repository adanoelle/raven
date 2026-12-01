# Building and Running

All build commands use [just](https://github.com/casey/just), a modern command
runner. Run `just` with no arguments to see available recipes.

## Quick Start

```bash
just build    # Configure + build (Debug)
just run      # Build + launch the game
just test     # Build + run Catch2 tests
```

## Available Commands

| Command           | Description                                                         |
| ----------------- | ------------------------------------------------------------------- |
| `just build`      | Debug build with Ninja. Creates `compile_commands.json` for clangd. |
| `just release`    | Optimised Release build (tests disabled, link-time optimised, stripped). |
| `just run`        | Build + launch `build/bin/raven`.                                   |
| `just test`       | Build + run tests via ctest.                                        |
| `just asan`       | Debug build with AddressSanitizer enabled.                          |
| `just fmt`        | Format all `.hpp` and `.cpp` files with clang-format.               |
| `just lint`       | Run clang-tidy static analysis.                                     |
| `just lint-changed` | Lint only what the branch changes relative to `main`, as CI does on a pull request. |
| `just book build` | Build the mdBook documentation.                                     |
| `just book serve` | Serve the book locally with live reload.                            |
| `just book clean` | Remove generated book output.                                       |
| `just api build`  | Generate Doxygen API reference (HTML + XML).                        |
| `just api serve`  | Serve API docs locally at `localhost:8080`.                         |
| `just api clean`  | Remove generated API output.                                        |
| `just clean`      | Remove `build`, `build-release` and `build-asan`. The lighting and docs build directories (`build-lit`, `build-bench`, `build-docs`) are left; delete them by hand. |
| `just run-lit`    | Build with shader lighting and its development tools, and run. F1 opens its controls. |
| `just check-lit`  | Check the lighting works on this machine's GPU driver; saves the lit frame. |
| `just bench-lit`  | Time the lighting pass (Release build); writes `lighting-benchmark.csv`. |
| `just shaders`    | Compile the shaders in `src/rendering/shaders/` to the committed headers. |
| `just export-art` / `just export-tiles` | Export Aseprite sources in `art/` to `assets/` ([Tools and Generators](../tools.md)). |
| `just lighting-tables`, `just lit-live`, `just forest-edge-mockup` | Palette and lighting work with Pigment ([Working with Pigment](../art/working-with-pigment.md)). |
| `just watch`      | Auto-rebuild on source changes (requires `entr`).                   |

## CMake Options

These are set via `-D` flags during configuration:

| Option               | Default | Description                           |
| -------------------- | ------- | ------------------------------------- |
| `RAVEN_ENABLE_TESTS` | `ON`    | Build the Catch2 test suite.          |
| `RAVEN_ENABLE_ASAN`  | `OFF`   | Enable AddressSanitizer + UBSan.      |
| `RAVEN_ENABLE_IMGUI` | `ON`\* | Compile the Dear ImGui debug overlay. |
| `RAVEN_PLATFORM_CONSOLE` | `OFF` | Console target: hides desktop-only display options (fullscreen, window scale, vsync). |
| `RAVEN_BUNDLED_DEPS` | `OFF`   | Build SDL3/SDL3_image from source via CPM even if system packages exist. |
| `RAVEN_ENABLE_SHADER_LIGHTING` | `OFF` | Light the world with a shader ([ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md)). Off until that record is accepted. |
| `RAVEN_ENABLE_LIGHTING_TOOLS` | `ON`\* | The lighting's development tools: the check and benchmark, file watching, and the `RAVEN_START_ROOM`, `RAVEN_MOCKUP` and `RAVEN_LIGHTING_TABLES` variables. Only has an effect with shader lighting on. |
| `RAVEN_ENABLE_STEAM` | `OFF`   | Link the Steamworks SDK ([ADR-0021](../decisions/0021-optional-steamworks.md)). |

\* Defaults to `OFF` for `Release` builds; `just release` and the Nix package
pass `RAVEN_ENABLE_IMGUI` explicitly, and the recipes that need the lighting
tools in a Release build (`check-lit`, `bench-lit`) turn them on.

## Offline / Console Builds

CPM downloads EnTT, nlohmann_json, spdlog, LDtkLoader, Dear ImGui, and Catch2
at configure time. For an isolated machine, populate a source cache once while
online and reuse it:

```bash
CPM_SOURCE_CACHE=/path/to/cpm-cache cmake -B build -G Ninja
```

Configure with the same `CPM_SOURCE_CACHE` on the isolated machine and nothing
is fetched. CI does exactly this (see `.github/workflows/ci.yml`).

## Build Outputs

- `build/bin/raven` — the game executable (Debug)
- `build/bin/assets` — symlink to the `assets/` directory
- `build-release/bin/raven` — Release build
- `build-docs/book/` — generated mdBook HTML
- `build-docs/api/` — generated Doxygen HTML
- `build-docs/doxygen-xml/` — generated Doxygen XML
