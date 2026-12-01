#!/usr/bin/env python3
"""Pad a GIMP palette so every ramp starts a new row.

    python3 tools/pad_palette.py art/palettes/forest-edge.gpl

`pigment export --gpl` writes the swatches one after another, named "Grass 1",
"Grass 2" and so on. Ramps differ in length, so in Aseprite's palette panel
they run into each other. This rewrites the file in place with each ramp
filled out to the length of the longest, so with the panel that many swatches
wide there is one ramp a row.

The filler is the outline colour. It is dark enough that the lighting leaves
it alone, so drawing with it by accident does no harm.

Running it again on a padded file changes nothing.
"""

import sys
from pathlib import Path

FILLER = (10, 7, 9)
FILLER_NAME = "(outline)"


def main():
    path = Path(sys.argv[1])
    header, ramps = [], []
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split(None, 3)
        if len(parts) < 4 or not all(p.isdigit() for p in parts[:3]):
            if not line.startswith("Columns:"):
                header.append(line)
            continue
        name = parts[3]
        if name == FILLER_NAME:
            continue
        ramp = name.rsplit(" ", 1)[0]
        if not ramps or ramps[-1][0] != ramp:
            ramps.append((ramp, []))
        ramps[-1][1].append((tuple(int(p) for p in parts[:3]), name))

    width = max(len(swatches) for _, swatches in ramps)
    out = [header[0], header[1], f"Columns: {width}"] + header[2:]
    for _, swatches in ramps:
        swatches = swatches + [(FILLER, FILLER_NAME)] * (width - len(swatches))
        out += [f"{r:3d} {g:3d} {b:3d}\t{name}" for (r, g, b), name in swatches]
    path.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"padded {path}: {len(ramps)} ramps, {width} swatches a row")


if __name__ == "__main__":
    main()
