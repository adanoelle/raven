# Development Environment

Raven uses a [Nix flake](https://nixos.wiki/wiki/Flakes) to define a fully
reproducible development environment. Every tool, library, and compiler version
is pinned — no "works on my machine" problems.

## Prerequisites

1. Install [Nix](https://nixos.org/download/) with flakes enabled.
2. Install [direnv](https://direnv.net/) (optional but recommended).

## Entering the Dev Shell

```bash
# Option A: manual
nix develop

# Option B: automatic with direnv (.envrc is already in the repository)
direnv allow
```

## What's in the Shell

### Build Toolchain

- **GCC 14** — C++20 compiler
- **CMake** + **Ninja** — build system
- **pkg-config** — finds system libraries

### C++ Tooling

- **clang-tools** — clangd (LSP), clang-format, clang-tidy
- **cppcheck** — additional static analysis
- **include-what-you-use** — header hygiene

### Debugging & Profiling

- **GDB** — debugger
- **Valgrind** — memory error detection
- **RenderDoc** — GPU frame capture and debugging
- **Tracy** — real-time frame profiler (great for games)

### Asset Tools

- **LibreSprite** — open-source pixel art editor (Aseprite fork)
- **Audacity** — audio editing
- **FFmpeg** — audio/video conversion

LDtk, the level editor, is deliberately not in the shell: install it on the
machine ([Tools and Generators](../tools.md) says why). Any LDtk 1.5 will do.

### Shader Tools

Compiling the lighting shaders needs a second shell, `nix develop .#shaders`
(sdl3-shadercross and xxd). Only editing a shader needs it; `just shaders`
enters it for you. The compiled headers are committed.

### Documentation

- **mdbook** — builds this book from Markdown sources
- **doxygen** — builds the API reference

### Build Dependencies (linked at compile time)

- SDL3, SDL3_image
- OpenGL libraries (libGL, libGLU)
- X11 libraries (input, cursor, display)
- Audio backends (PulseAudio, ALSA)

## CPM Dependencies (fetched by CMake)

These are pulled automatically at configure time by
[CPM.cmake](https://github.com/cpm-cmake/CPM.cmake):

- **EnTT 3.13.2** — Entity Component System
- **nlohmann/json 3.11.3** — JSON parsing
- **spdlog 1.15.3** — logging
- **LDtkLoader 1.5.3.1** — reads LDtk level files
- **Catch2 3.7.0** — testing framework
- **Dear ImGui 1.91.8** — debug UI (optional, SDL3 backends)

Outside the Nix shell, when CMake finds no system SDL3 (3.4 or newer) or
SDL3_image, CPM builds them from source too (SDL 3.4.12, SDL_image 3.2.4).
