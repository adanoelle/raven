# The Art Loop: Pigment, Aseprite, the Game

How a piece of art gets from an idea to something on screen in a lit room,
told through one example: the fire in the forest edge. Every piece of art in
Raven goes round the same loop.

```
Pigment            Aseprite              the game
colors      ->     pixels        ->      seen in a room, under light
   ^                                          |
   +------------- change what looks wrong ----+
```

The loop is short on purpose. Colors are judged in the game, not on a swatch
strip, so the sooner a piece is on screen the better.

The details of each tool are in their own pages:
[Working with Pigment](working-with-pigment.md),
[Aseprite Setup Guide](art-aseprite-guide.md) and
[Art Files and Organization](art-organization.md). This page is the order
to do things in.

---

## The Example: A Fire

The forest edge has fires placed in its rooms. Each gives warm light to the
ground around it. To begin with, the flame was three rectangles drawn by the
code. Here is how it became an animated sprite.

### 1. Decide what it is

Three questions settle most of what follows.

| Question                         | For the fire                                         |
| -------------------------------- | ---------------------------------------------------- |
| Does light act on it?            | No. A flame gives light; it does not take it         |
| Does it animate?                 | Yes: one loop                                        |
| Is it a tile or a thing placed?  | Placed, as a `Fire` entity in LDtk                   |

The first answer matters most. The game's lighting finds what material a
pixel is from its exact color, and then moves that color along its ramp.
Art that light acts on must use only the palette's swatches. Art that light
does not act on, like a flame, a bullet or a character, keeps the colors it
was drawn in.

### 2. Colors, in Pigment

The forest edge's palette had no yellow or orange, so the fire needed a ramp
of its own.

1. Open `art/palettes/forest-edge.pigment` in Pigment with **File → Open**.
   (Import Palette is for `.gpl` files and will not show a project.)
2. Add a ramp named `Fire`: five swatches from deep red through orange to
   pale yellow.
3. Because light does not act on it, the ramp is named as unlit in the
   `lighting-tables` recipe in the `justfile`, with `--unlit Fire`. This
   keeps the flame's colors from ever standing for a lit material.
4. Run `just lighting-tables`. It rebuilds the lighting tables and writes
   `forest-edge.gpl`, the palette file Aseprite loads.

A lit material is the same, without step 3. Its ramp wants four to six
swatches, at least two steps apart on the lighting ladder, and no swatch
shared with another lit ramp
([Drawing for lit art](working-with-pigment.md#drawing-for-lit-art)).

### 3. Pixels, in Aseprite

One file for each thing that animates or is designed on its own. The fire is
`art/vfx/fire.aseprite`.

| Choice    | For the fire                              | Why                                          |
| --------- | ----------------------------------------- | -------------------------------------------- |
| Canvas    | 16x16                                     | One tile; every frame shares the canvas      |
| Anchor    | Base of the fire at the bottom centre     | So the loop does not slide                   |
| Tags      | One, `burn`, looping                      | A tag is an animation; its name is the clip  |
| Frames    | Four, 100 ms each                         | Timings are read from Aseprite               |
| Layers    | `flame` and `base`                        | Flame in the Fire ramp; logs in Wood         |
| Palette   | `art/palettes/forest-edge.gpl`            | Loaded when the file was made                |

Two habits while drawing:

- **Pick colors from the palette panel only.** Aseprite shows a red "!"
  beside the foreground color when it is not a swatch. For lit art that
  pixel would not take light.
- **Drag the palette panel six swatches wide.** The exported palette is
  padded so each row is then one ramp, dark to light. The near-black cells
  filling out the short rows are the outline color, which light never
  touches.

### 4. Export

```
just export-art art/vfx/fire.aseprite
```

This writes `assets/sprites/fire.png`, one row for each tag, and
`assets/sprites/fire.json`, the frames and their timings. The file's name is
the sheet's name. Nothing is ever drawn directly into `assets/`.

### 5. Wire it in, once

A new sheet is registered once in `assets/data/config.json`, with its frame
size and its `.json`. Something in the game then has to draw it. For the
fire that was a small change to the code, which draws the `burn` clip at
each `Fire` entity. This step is a request to whoever is doing the code; it
is not part of the loop after the first time.

### 6. See it in a room

```
RAVEN_START_ROOM=Forest_Edge just run-lit
```

The forest edge's test room has three fires. **F1** opens the lighting
controls: ambient, fire radius and strength, and a switch for the lighting
itself. `just lit-live` does the same and also rebuilds the tables whenever
the Pigment project is saved, so a palette change shows without a restart.

### 7. Judge it there, and go round again

What to look for, and where each fix lives:

| What looks wrong                         | Change it in                                       |
| ---------------------------------------- | -------------------------------------------------- |
| A color is too loud or too grey          | Pigment: the ramp. Then `just lighting-tables`     |
| The shape or motion                      | Aseprite. Then `just export-art`                   |
| The glow is too strong or tints too much | The light's strength in the `lighting-tables` recipe |
| The room is too dark or too bright       | The level's `ambient` field in LDtk                |
| It sits too high or low on its glow      | An offset in the code; ask                         |

Expect at least two rounds. The forest edge's palette took four: fitted to
the reference board, muted, firelight halved, room brightened
([what that taught](area-palettes.md#what-the-forest-edge-taught)).

### 8. Commit

Commit the source and its export together: the `.aseprite` with its `.png`
and `.json`, or the `.pigment` with its `.gpl`, preview and tables. A commit
with one and not the other means the two have drifted.

---

## The Same Loop for Other Art

| Art              | Pigment                         | Aseprite                                   | Export                 | See it                         |
| ---------------- | ------------------------------- | ------------------------------------------ | ---------------------- | ------------------------------ |
| A fire, an effect | Unlit ramp                     | `art/vfx/<name>.aseprite`, a tag per loop  | `just export-art`      | A room that places it          |
| An area's tiles  | Lit ramps, one per material     | `art/tiles/<area>.aseprite`                | `just export-tiles`    | The area's test room           |
| A character      | Its own ramps; unlit today      | `art/characters/<name>/<name>.aseprite`    | `just export-art`      | Any room, as that class        |
| A mockup         | The area's palette              | `art/mockups/<area>.aseprite`              | None; it is a sketch   | `just mockup-lit`              |

For tiles, one extra check holds the sheet to the palette:
`just check-forest-edge` lists any pixel that is not a swatch.

A room is not made of Aseprite files. It is a level in LDtk, which places
tiles from the area's tileset and entities such as fires. Aseprite makes the
pieces; LDtk puts them together. The mockup is where a room is painted
freely to find its look, before any of it is redrawn as tiles.

## Where Things Get Stuck

- **A `.pigment` file does not show in the file dialog.** That is Import
  Palette. Use File → Open.
- **A color does not respond to light.** It is not a swatch of a lit ramp:
  look for the red "!" in Aseprite, or run `just check-forest-edge`.
- **Pigment refuses to build the tables.** Two lit ramps share a color
  ([When Pigment refuses a palette](working-with-pigment.md#when-pigment-refuses-a-palette)).
- **The palette changed under art already drawn.** `just recolor-forest-edge`
  moves drawn colors to the new swatches, but it pairs ramps by their order.
  If ramps were added, removed or reordered, check its list before trusting
  it.
- **The export did nothing.** A sheet the export script did not make itself
  is not replaced without `--force`.
