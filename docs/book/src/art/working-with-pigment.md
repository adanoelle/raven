# Working with Pigment

How to work on Raven's palettes and lighting with Pigment open beside the game,
and how to change Pigment itself while doing so. For what Pigment is, see
[Pigment — Palette Tool](pigment.md); for which colors and why, see
[World and Color Script](color-script.md).

Pigment is developed alongside Raven, and Raven is its first user. The rules for
what goes into Pigment, and where, are a decision record in Pigment's own book
(ADR-0021 there). This page covers only the day-to-day.

---

## What lives where

Raven depends on files that Pigment writes, never on Pigment's code. All of them
are committed here, so the game builds without Pigment installed.

| File                                | What it is                                          | Made by                 |
| ----------------------------------- | --------------------------------------------------- | ----------------------- |
| `art/palettes/forest-edge.pigment`  | The palette: the source of truth. Edit this         | You, in Pigment         |
| `art/palettes/forest-edge.gpl`      | The same swatches as a palette for Aseprite         | `pigment export`        |
| `art/palettes/forest-edge.png`      | The swatches as an image, one ramp a row            | `pigment export`        |
| `assets/data/lighting/forest-edge/` | The lookup tables the lighting shader reads         | `pigment table`         |
| `assets/tilesets/forest-edge.png`   | Placeholder tiles painted in the palette's swatches | `just forest-edge-room` |

Never edit the generated ones by hand: the next export overwrites them. The
layout of the tables is described in Pigment's command-line reference.

In Pigment, **open** the `.pigment` file (Ctrl+O). Importing the `.gpl` builds
new ramps from its colors and is not the same palette.

## One-time setup

1. Check Pigment out at `~/src/pigment` and run `just cli` there. That builds
   the command-line tool, `pigment`.
2. Have `pigment` on your `PATH`. The Nix configuration's `gamedev` aspect links
   `~/.local/bin/pigment` to that build. Without it, set `PIGMENT` to the
   binary's path when running the recipes below.

## The loop

| You want to                   | Run              | Where   |
| ----------------------------- | ---------------- | ------- |
| See lighting change as you go | `just lit-live`  | Raven   |
| Edit the palette              | `just dev`       | Pigment |
| Change the tool itself        | `just cli-watch` | Pigment |

`just lit-live` starts the game on the forest edge's tables and watches two
things: the palette's project file and the `pigment` binary. When either changes
it rebuilds the tables and the Aseprite palette, and the running game reads the
tables again within a second.

So there are two loops, and both end in the game:

- **Edit a ramp** in Pigment and save. The game changes.
- **Edit Pigment's code** with `just cli-watch` running. The tool is rebuilt,
  the tables are rebuilt, the game changes.

The pieces also run on their own: `just lighting-tables` rebuilds once,
`just lighting-watch` is the watcher without the game, and in the game's F1
panel "Reload tables" reads the files again.

## The test room

`just lit-live` starts in `Forest_Edge`, a room built to show the palette
under light: grass, a dirt path, a stone ruin with mossy slabs, a pond and a
ring of trees, with three fires. It is a clearing at midday, so its `ambient`
is -1, close to the colors as painted. Moss is drawn in the grass's greens
and fallen leaves in the wood's browns; the White and Red ramps have no
placeholder tiles yet. Its tiles are placeholders made by
`tools/forest_edge_test_room.py`: noise and a few strokes, in which every pixel
is a swatch of the palette.

Because the tiles are painted with the palette's own swatches, changing a
swatch's color leaves them drawn in the old one. After such a change, run
`just forest-edge-room` to repaint the tiles and the room, then restart the
game: tiles are read when a room loads. Changing only the light, or what lies
between and beyond the swatches, needs neither.

To start in another room, set `RAVEN_START_ROOM` to a level's name in
`assets/maps/raven.ldtk`. The first stage's enemies appear there. This, the
mockup and the tables being read again as they change are development tools:
they are built in only with `RAVEN_ENABLE_LIGHTING_TOOLS`, which is on for the
debug builds these recipes make and off for a release build.

## Drawing an area's tiles

The order that wastes the least drawing:

1. **Settle the palette** in the test room, with `just lit-live`.
2. **Paint a mockup.** `just forest-edge-mockup` makes
   `art/mockups/forest-edge.aseprite`: a blank canvas the size of a room, with
   the palette loaded and a 16-pixel grid. Paint one screen of the area as a
   single picture. It is never exported; it is where the look gets decided.
   `just mockup-lit` then plays it under the lighting: the picture stands in for
   the test room's tiles, with the room's fires, and changes in the game each
   time you save in Aseprite. Only the room's outer edge is solid. Give the
   recipe another Aseprite file or a PNG to play that instead.
3. **Make the tileset file.** `just forest-edge-template` makes
   `art/tiles/forest-edge.aseprite`, filled with the placeholder tiles to draw
   over. Each tile sits once along the top with a named slice around it (View >
   Show > Slices), and below is a patch of ground laid with the tiles: redraw a
   tile and every copy in the patch changes, which shows how it repeats.
4. **Draw, export, look.** `just export-tiles` writes
   `assets/tilesets/forest-edge.png` from the file. Restart the game to see it:
   tiles are read when a room loads.
5. **Check the colors.** `just check-forest-edge` lists every color in the sheet
   that is not a swatch, how many pixels use it and where the first one is.

Two things to keep in mind while drawing:

- **Keep the tiles in their order, and add new ones at the end of a layer.**
  Rooms refer to tiles by number. The first tile of each layer is Aseprite's
  empty tile and stays empty.
- **Outline color.** The lighting treats anything darker than lightness 0.15 as
  outline, which is nearly black: about `#0c0c0c`. A lighter outline color also
  stays unlit as long as it is not close to a swatch, but the check will report
  it; add `--allow` with that color to the `check-forest-edge` recipe.

### When the palette changes under drawn art

Art holds the palette's colors as they were when it was drawn. After a ramp is
refitted, the old colors in the art are no longer swatches, and stop being lit.
`just recolor-forest-edge` moves them:

1. Change the ramp in Pigment and save. Do not commit yet.
2. Run `just recolor-forest-edge`. It compares the palette with the committed
   one, lists each color that moved and the swatch now in its place, replaces
   those colors in the tileset and mockup files, and exports the tiles.
3. Look at the result, then commit the palette and the art together.

A swatch is paired with the swatch at the same place along its ramp, so a
refitted ramp keeps its shading. If the palette change is already committed,
name the revision the art was drawn with: `just recolor-forest-edge HEAD~1`.
Lines starting with `;` in the list are notes, for a ramp that was removed or a
color that two ramps shared.

### Edges placed by LDtk

Grass and dirt in the test room are not placed tile by tile. The level has a
layer called `Ground`, painted with two brushes, Grass and Dirt, and LDtk
chooses the tiles from rules: a random grass or dirt tile for each cell, and
where dirt meets grass, a strip of grass growing over the dirt's edge.

Three tiles do every edge, because the rules flip them:

| Tile              | Drawn as                             | Also used for           |
| ----------------- | ------------------------------------ | ----------------------- |
| `grass_edge_top`  | Grass along the top, the rest clear  | The bottom edge         |
| `grass_edge_side` | Grass along the left, the rest clear | The right edge          |
| `grass_corner`    | Grass in the top-left corner only    | The other three corners |

So an edge cannot have a lit side and a shaded side; draw these three evenly
lit. To paint in LDtk, open `assets/maps/raven.ldtk`, pick the `Ground` layer
and a brush; the rules are under the layer's **Rules** button, in the group
"Grass over dirt". Stone, walls, water and trees are still placed by hand on the
`Tiles` layer above.

`just forest-edge-room` writes the whole `Forest_Edge` level again from the map
in `tools/forest_edge_test_room.py`, so it discards anything painted in that
level in LDtk. Paint a level of your own to keep.

Once the tileset file exists, `just forest-edge-room` leaves the tiles alone and
rebuilds only the room. The placeholder tiles and the template are made by
`tools/forest_edge_test_room.py` and `tools/gen_tileset_template.lua`.

## Which rooms use the palette

A level says which tables light it. In LDtk, select the level and set its
`lighting` field to the palette's name, `forest-edge`; the game switches tables
on entering the room. A level that leaves the field empty is lit with the
whole-game tables. The `ambient` field sets how dark the room starts, in ramp
steps (negative is darker); empty leaves the default.

The names come from `LIGHTING_TABLE_SETS` in `src/rendering/lighting_pass.hpp`,
where a new palette's tables are added. The F1 panel can still switch tables and
ambient light by hand, until the next room.

## Changing the lights

A colored light is one layer of the tables, made from one color. The forest edge
has two, named in the `lighting-tables` recipe in the `justfile`:

```
--light Electric=#6aa5d2 --light Ember=#e8843a:20
```

| Light      | Who casts it  | What it does                             |
| ---------- | ------------- | ---------------------------------------- |
| `Electric` | Enemy bullets | Tints what it brightens blue-white       |
| `Ember`    | Placed fires  | Tints what it brightens orange           |
| (none)     | Player light  | Brightens only, along each ramp as drawn |

Change a color, or the number after the colon: how far colors move toward the
light's, in percent, 70 when left out. The game finds the two layers by these
names, so keep `Electric` and `Ember` as they are. Where the two meet, the
stronger takes each pixel; they are not blended, because a blend would be a
color outside the palette.

Ramps that light should not act on are named in the same recipe, with `--unlit`.
The forest edge has one, `Fire`: the flame of a placed fire is drawn after the
lighting, in its own reds, oranges and yellows, and is not itself lit.

The recipe also pads the exported `forest-edge.gpl` so every ramp starts a new
row (`tools/pad_palette.py`). In Aseprite, drag the palette panel to six
swatches wide and each row is one ramp, dark to light. The dark cells that
fill out the short ramps are the outline color.

The lighting pass has room for one more colored light per set of tables.

## When Pigment refuses a palette

`pigment table` writes nothing when one color would stand for two ramps, because
the shader finds a pixel's ramp from its color alone. The terminal names the two
ramps and the color, and the game keeps the last good tables.

The usual causes:

- **Linked ramps.** Linking shares dark swatches between ramps on purpose. For
  lit ramps, either do not link them, or keep the shared swatches darker than
  lightness 0.15, where they count as outline and are never lit.
- **Two ramps that drifted together.** `pigment check` lists near-duplicates
  before they collide.

A warning that two swatches of one ramp share a step is not a refusal: the two
become one color under light. Space swatches at least 0.08 apart in lightness.

## Drawing for lit art

- Draw 4 to 6 swatches a ramp. The tables stretch each ramp to 24 steps; the
  light moves along those.
- Keep the lightest swatch at or below lightness 0.76 and the darkest lit one at
  or above 0.24, so light and shadow have room.
- Keep outline colors below lightness 0.15.
- Use only palette colors. A color the tables do not know is left as drawn,
  which is right for bullets and the HUD and wrong for a wall.

## When something in Pigment gets in the way

File it in Pigment's repository with the `found-making-raven` label. What slows
Raven down is what will slow a buyer down, so that list is Pigment's roadmap.

If Raven needs something Pigment cannot do, it is built in Pigment's
command-line tool first, where it may be specific to Raven. Whether it ever
reaches the app is decided separately.

## Committing

After a palette change, commit the project file and everything exported from it
together: the `.pigment`, the `.gpl`, the `.png`, the tables directory and, if
`just forest-edge-room` was run, the placeholder tiles and the map. A commit
with only some of them leaves the game and the palette disagreeing.
