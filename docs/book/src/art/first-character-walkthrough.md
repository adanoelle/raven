# First Character: A Walkthrough

The concrete route from blank template to a playable character in the
game — every file path, tool, and command in order. The
[Character Animation Process](character-animation-process.md) explains
*why* the steps are ordered this way; this page is the route itself, with
the [Knight](characters/knight.md) as the running example. Every later
character follows the same path with different names.

One thing worth noticing up front: none of the generator scripts in
`tools/` appear below. The templates are already committed, the
placeholders die by being overwritten, and Pigment is its own app —
that's by design.

---

## 1. Silhouettes — template only, no palette yet

The silhouette phase needs exactly one color (black), so palette work
waits. It's easier to design ramps once the winning shape shows how many
pixels the hair actually gets and how much armor surface there is to
shade.

- Open `art/templates/medium_32x32.aseprite`, then **File > Save As** →
  `art/characters/knight/sketches/YYYY-MM-DD-silhouettes.aseprite`
- The bottom layer is the locked guide layer (cyan body box, orange
  proportion lines, red feet line); drawing happens on the `art` layer
  above it
- Draw **5–10 solid black silhouettes**, one per frame — vary pauldron
  width, hair mass, sword at rest vs. ready. Feet on the red line, head
  top near the first orange line
- Pick the winner by squint at 1x and 2x zoom
- Settle the `flip_x` question here: the sprite mirrors for leftward
  movement ([spec §6](art-spec.md#6-facing-directions)), so the
  broadsword switches hands — asymmetric designs are chosen knowing that

## 2. Bank the winner (optional, worth it)

Save the winning head/torso/leg masses as
`art/templates/chibi_mannequin_32x32.aseprite` (no mannequin exists yet;
this would be the first) and as locked
[custom brushes](art-aseprite-guide.md#4-silhouette-blocking). Twenty
minutes now, and every future character and frame starts from consistent
volumes.

## 3. Palette — Pigment, with the silhouette in view

The character's page makes the color *decisions* (for the knight:
gold hair ~3 shades, burgundy/bronze armor ~3, skin 2, near-black
undersuit — see the
[working draft](characters/knight.md#color-palette-working-draft));
[Pigment](pigment.md) makes those ramps *good* — the metal preset for
armor, a hue-shifted ramp for the gold, ramp linking so both share a
dark end.

- Save the Pigment project in `art/palettes/` and export its **`.gpl`**
  beside it. The project is the source of truth
  ([Art Files and Organization](art-organization.md)); where a character's
  palette sits next to the area palettes is not decided yet (2026-12-01), so
  check [Working with Pigment](working-with-pigment.md) before naming the
  file
- If Pigment gets in the way, note what it would not do rather than
  picking hexes in Aseprite: a color that exists only in Aseprite is not in
  the project, and the next export from Pigment will not have it

## 4. Load palette + render the key frame

- Duplicate the template again →
  `art/characters/knight/knight.aseprite`. This is the **canonical
  working file** from here on; the sketches stay behind as design
  history
- Load the palette: palette options button (top-left of the palette
  panel) → **Load Palette** → the `.gpl` exported above
- Copy the winning silhouette in, then render frame 1 fully: outline,
  hair, armor, sword
- Run the [context checks](character-animation-process.md#3-context-checks-before-animating-anything)
  *before animating*: 1x/2x, black-fill test, against the darkest and
  brightest environment swatches, next to a grunt. This is where Pigment
  round-trips — if the gold washes out on daylight tiles, fix the ramp
  there, re-export, reload

## 5. Animate idle, then walk

- Idle: 4 frames, tagged `idle`. Walk: 6 frames, tagged `walk`
  (timings in the [spec's player table](art-spec.md#4-animation-frame-counts-and-timing))
- Onion skinning on, feet welded to the red line
- Update the hex values and any resolved Open Questions on the
  character's book page while they're fresh

## 6. Export — alongside the placeholder

Run `just export-art`. It exports every Aseprite file under `art/` (By
Rows, split tags, no border padding) to `assets/sprites/knight.png` plus
`knight.json`, which carries the frame tags and the frame durations you
set. To export just this file:

```bash
just export-art art/characters/knight/knight.aseprite
```

This does **not** overwrite the placeholder bird. The knight is its own
sheet: register it in `assets/data/config.json` under a new id
(`knight`) and point the class recipe at it (`apply_knight` sets the
`Sprite` sheet id — see [Player Classes](../architecture/player-classes.md)).
Add `"animations": "assets/sprites/knight.json"` to the entry so the
game uses your tags and timing. `player.png` stays as the sheet for
classes without final art. A sheet with only `idle` and `walk` tags is
fine: until `attack` and `dash` exist, those actions play the walk clip,
and the log names the missing tags.

## 7. `just run`

The character is in the game. Ten minutes in real rooms answers what no
preview can: does the idle read under bullets, does the walk carry the
intended personality, does the signature color survive the darkest
stage? The edit → export → `just run` loop is seconds long — iterate on
these two rows until the character *feels* right before investing in the
expensive frames.

## 8. Action rows, one at a time

Attack (4f @ 12 fps, weapon breaking into the padding), dodge
(3f @ 15 fps), hurt, death — each tagged, exported, and checked in-game
as it's finished. When the attack and dodge rows land, the code switches
off the walk-row reuse and plays them for real (a small, known change —
flag it when the rows are in).

## 9. Commit as it goes

Source and export travel together, per
[Art Files and Organization](art-organization.md): `knight.aseprite` +
`knight.png` in the same commit, one line of *why* in the message. The
first finished sheet earns a [devlog](../devlog/2026-02-08-project-setup.md)
entry.
