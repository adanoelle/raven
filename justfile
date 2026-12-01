# raven — development commands

mod book 'docs/book.just'
mod api 'docs/api.just'

default:
    @just --list

# Configure and build (Debug)
build:
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    cmake --build build -j$(nproc)
    @# Symlink compile_commands.json for clangd
    @ln -sf build/compile_commands.json .

# Configure and build (Release)
release:
    cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DRAVEN_ENABLE_TESTS=OFF -DRAVEN_ENABLE_IMGUI=OFF
    cmake --build build-release -j$(nproc)

# Build and run the game
run: build
    ./build/bin/raven

# Build and run with shader lighting (ADR-0028) and its development tools. F1 opens its controls.
run-lit:
    cmake -B build-lit -G Ninja -DCMAKE_BUILD_TYPE=Debug -DRAVEN_ENABLE_SHADER_LIGHTING=ON -DRAVEN_ENABLE_TESTS=OFF
    cmake --build build-lit -j$(nproc)
    ./build-lit/bin/raven

# Time the shader lighting prototype on this machine (Release build).
# Prints a table and writes lighting-benchmark.csv.
bench-lit:
    cmake -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release -DRAVEN_ENABLE_SHADER_LIGHTING=ON -DRAVEN_ENABLE_LIGHTING_TOOLS=ON -DRAVEN_ENABLE_TESTS=OFF
    cmake --build build-bench -j$(nproc)
    ./build-bench/bin/raven --bench-lighting lighting-benchmark.csv

# Rebuild the forest edge's lighting tables from its Pigment project.
# Needs Pigment's command-line tool: `just cli` in the Pigment repository,
# then put the binary on PATH or name it in PIGMENT.
lighting-tables:
    ${PIGMENT:-pigment} table art/palettes/forest-edge.pigment --out assets/data/lighting/forest-edge --light Electric=#6aa5d2 --light Ember=#e8843a:20 --unlit Fire
    ${PIGMENT:-pigment} export art/palettes/forest-edge.pigment --name "Raven forest edge" --gpl art/palettes/forest-edge.gpl --png-grid art/palettes/forest-edge.png
    python3 tools/pad_palette.py art/palettes/forest-edge.gpl

# Rebuild the forest edge's placeholder tiles and test room from its palette.
# Run after `just lighting-tables` when a ramp's swatches have changed.
forest-edge-room:
    python3 tools/forest_edge_test_room.py

# Make a blank screen-sized Aseprite file with the forest edge's palette, for
# painting a mockup of the area. Will not overwrite one that exists.
forest-edge-mockup:
    #!/usr/bin/env bash
    set -euo pipefail
    out=art/mockups/forest-edge.aseprite
    if [ -e "$out" ]; then echo "$out exists; delete it to start again" >&2; exit 1; fi
    mkdir -p art/mockups
    # The ground starts as the middle swatch of Grass
    fill=$(python3 -c 'import json; d=[r for r in json.load(open("assets/data/lighting/forest-edge/table.json"))["ramps"] if r["name"]=="Grass"][0]["drawn"]; print(d[len(d)//2]["color"][1:])')
    aseprite -b --script-param palette="$PWD/art/palettes/forest-edge.gpl" --script-param fill="$fill" \
        --script-param out="$PWD/$out" --script tools/gen_mockup.lua

# Make the forest edge's tileset file, art/tiles/forest-edge.aseprite, filled
# with the placeholder tiles to draw over. Will not overwrite one that exists.
# From then on the tiles come from that file: `just export-tiles`.
forest-edge-template:
    #!/usr/bin/env bash
    set -euo pipefail
    out=art/tiles/forest-edge.aseprite
    if [ -e "$out" ]; then echo "$out exists; delete it to start again from placeholders" >&2; exit 1; fi
    python3 tools/forest_edge_test_room.py
    aseprite -b --script-param sheet="$PWD/assets/tilesets/forest-edge.png" \
        --script-param palette="$PWD/art/palettes/forest-edge.gpl" \
        --script-param ground="$(python3 tools/forest_edge_test_room.py --layout | sed -n 1p)" \
        --script-param overlay="$(python3 tools/forest_edge_test_room.py --layout | sed -n 2p)" \
        --script-param out="$PWD/$out" --script tools/gen_tileset_template.lua

# After changing the forest edge's palette: move the colors already drawn in
# its tileset and mockup files to the new swatches, and export the tiles.
# `old` is the git revision holding the palette the art was drawn with, so
# run this before committing the changed palette (or name an older revision).
recolor-forest-edge old="HEAD":
    #!/usr/bin/env bash
    set -euo pipefail
    project=art/palettes/forest-edge.pigment
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    git show "{{old}}:$project" > "$work/old.pigment"
    ${PIGMENT:-pigment} remap "$project" --from "$work/old.pigment" | tee "$work/map"
    just lighting-tables
    for file in art/tiles/forest-edge.aseprite art/mockups/forest-edge.aseprite; do
        if [ -e "$file" ]; then
            aseprite -b "$file" --script-param map="$work/map" \
                --script-param palette="$PWD/art/palettes/forest-edge.gpl" \
                --script tools/recolor_aseprite.lua
        fi
    done
    if [ -e art/tiles/forest-edge.aseprite ]; then
        just export-tiles art/tiles/forest-edge.aseprite
    fi

# Check the forest edge's tiles use only its palette's colors, as the
# lighting will see them. Needs Pigment's command-line tool.
check-forest-edge:
    ${PIGMENT:-pigment} check art/palettes/forest-edge.pigment --lit --sheet assets/tilesets/forest-edge.png

# Rebuild the forest edge's tables each time its Pigment project is saved,
# or Pigment's command-line tool is rebuilt (`just cli-watch` in Pigment).
# The running game reads them again by itself. Ctrl+C stops it.
lighting-watch:
    #!/usr/bin/env bash
    project=art/palettes/forest-edge.pigment
    tool=$(command -v "${PIGMENT:-pigment}")
    if [ -z "$tool" ]; then
        echo "No '${PIGMENT:-pigment}' on PATH: run 'just cli' in Pigment, or name the binary in PIGMENT" >&2
        exit 1
    fi
    echo "Watching $project and $tool"
    last=
    while true; do
        # -L: the tool is usually a link to Pigment's build directory
        now="$(stat -c %Y "$project" 2>/dev/null) $(stat -L -c %Y "$tool" 2>/dev/null)"
        if [ "$now" != "$last" ]; then
            last=$now
            just lighting-tables || echo "The tables were not rebuilt; the game keeps the last good ones"
        fi
        sleep 0.5
    done

# Run the lighting prototype with the forest edge's tables rebuilt as its
# Pigment project is saved: edit a ramp, save, and the game changes.
lit-live:
    #!/usr/bin/env bash
    just lighting-watch &
    watcher=$!
    trap 'kill $watcher 2>/dev/null' EXIT
    RAVEN_START_ROOM=Forest_Edge just run-lit

# Play a painted mockup under the lighting: the picture stands in for the
# forest edge test room's tiles, and changes in the game each time the file
# is saved. Takes an Aseprite file (its visible layers) or a PNG.
mockup-lit file="art/mockups/forest-edge.aseprite":
    #!/usr/bin/env bash
    set -euo pipefail
    src="{{file}}"
    if [ ! -e "$src" ]; then
        echo "$src does not exist (just forest-edge-mockup makes the forest edge's)" >&2
        exit 1
    fi
    case "$src" in
    *.png) picture=$(realpath "$src") ;;
    *)
        mkdir -p build-lit/mockup
        picture="$PWD/build-lit/mockup/$(basename "${src%.*}").png"
        export_picture() {
            # Written beside the picture and moved, so the game never reads half a file
            aseprite -b "$src" --save-as "${picture%.png}.new.png" >/dev/null &&
                mv "${picture%.png}.new.png" "$picture"
        }
        export_picture
        (
            last=$(stat -c %Y "$src")
            while sleep 1; do
                now=$(stat -c %Y "$src" 2>/dev/null || echo "$last")
                if [ "$now" != "$last" ]; then
                    last=$now
                    export_picture && echo "mockup exported"
                fi
            done
        ) &
        exporter=$!
        ;;
    esac
    just lighting-watch &
    watcher=$!
    trap 'kill $watcher ${exporter:-} 2>/dev/null' EXIT
    RAVEN_MOCKUP="$picture" RAVEN_START_ROOM=Forest_Edge just run-lit

# Compile the shaders in src/rendering/shaders/ to the committed headers
shaders:
    nix develop .#shaders -c src/rendering/shaders/build.sh

# Fail if the committed shader headers do not match their sources
shaders-check: shaders
    git diff --exit-code -- src/rendering/shaders

# Check the shader lighting works on this machine's GPU driver.
# Saves the lit frame as lighting-check.png.
check-lit:
    cmake -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release -DRAVEN_ENABLE_SHADER_LIGHTING=ON -DRAVEN_ENABLE_LIGHTING_TOOLS=ON -DRAVEN_ENABLE_TESTS=OFF
    cmake --build build-bench -j$(nproc)
    ./build-bench/bin/raven --check-lighting lighting-check.png

# Run tests
test: build
    cd build && ctest --output-on-failure

# Run with Address Sanitizer
asan:
    cmake -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DRAVEN_ENABLE_ASAN=ON
    cmake --build build-asan -j$(nproc)
    ./build-asan/bin/raven

# Export Aseprite art to sprite sheets and animation data (all of art/, or the given files)
export-art *files:
    tools/export_art.sh {{files}}

# Export Aseprite tilesets to assets/tilesets/ (all of art/tiles/, or the given files)
export-tiles *files:
    tools/export_tileset.sh {{files}}

# Format all source files
fmt:
    find src tests -name '*.hpp' -o -name '*.cpp' | xargs clang-format -i

# Run static analysis (needs the compile database the build writes).
# Headers are checked through the sources that include them.
lint: build
    find src -name '*.cpp' -print0 | xargs -0 -n 4 -P $(nproc) clang-tidy -p build --quiet

# Lint only what this branch changes relative to main, as CI does on a pull request
lint-changed: build
    git diff --name-only "$(git merge-base origin/main HEAD)" | tools/lint_files.sh \
        | xargs -0 -r -n 4 -P $(nproc) clang-tidy -p build --quiet

# Clean build artifacts
clean:
    rm -rf build build-release build-asan

# Watch for changes and rebuild (requires entr)
watch:
    find src -name '*.hpp' -o -name '*.cpp' | entr -c just run
