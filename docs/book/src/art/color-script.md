# World and Color Script

How color changes over a run, from the forest edge to the datacenters, and which
ramps that takes. This page sets direction for palettes; the rules for building
a single ramp stay in [Color Theory and Palette Design](color-theory.md) and
[Tileset Palette Design](tileset-palette.md).

**Status:** Draft, 2026-11-29. The setting, the three labs and the use of
Pigment are decided. Everything under "Proposed" is a starting point to be
tested against real colors sampled from the reference boards.

> **This page changes the setting.** The
> [Creative Vision](../creative-vision.md) and the tileset palette guide
> describe ruins of an ancient runic civilization and an alien threat. The
> setting below replaces that. Those pages have not been rewritten yet; see
> [Open questions](#open-questions) for what the change leaves undecided.

---

## The Setting

A misaligned AI has wrecked the neoliberal world. The AI labs are shattered and
the AI now walks around in robot bodies. Human civilization is trying to
survive.

A run starts at the forest outskirts of a major city, where nature has reclaimed
stone churches and broken homes. Level by level the protagonists move toward the
heart of the city, through the towers of the old AI labs, and down to the secret
datacenters buried under them.

## The One Idea

**The journey runs from color that nature makes to color that machines emit.**

At the start, color belongs to the world: leaves, moss, weathered stone, all lit
by the sun. By the end the world has no color of its own, and the only saturated
things on screen are the ones that glow.

## Decided

- **The arc.** Zelda-like greens and greys on the outskirts, then progressively
  darker and harsher environments.
- **Three labs, one level each.** Their look takes inspiration from OpenAI,
  Anthropic and DeepSeek.
- **Lab logo colors exist in the world** and are part of the palette.
- **Pigment is the source of the ramps.** Colors are sampled from reference
  boards, fitted to ramps in [Pigment](pigment.md), then adjusted by eye.

---

## Proposed: The Color Script

Four things change steadily over a run.

|                        | Outskirts          | Mid-city                    | Under the labs             |
| ---------------------- | ------------------ | --------------------------- | -------------------------- |
| Environment hues       | Greens, warm greys | Concrete, rust, faded paint | Near-monochrome blue-black |
| Where saturation lives | In the world       | Draining out                | Only in things that glow   |
| Light source           | Sun and fire, warm | Overcast, sodium lamps      | Screens and LEDs, cool     |
| Value range            | Mid-key, soft      | Lower, harder               | Low-key, high contrast     |

Under the lighting proposed in
[ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md), this is
mostly data: the ambient level drops area by area, and light sources change from
fires to electric light.

## Proposed: Areas

Five or six areas, the size of Blazing Beaks' six. That game also lets the
player choose between two areas after a boss, which would suit the labs.

| Stage                    | Areas                               | Palette role                          |
| ------------------------ | ----------------------------------- | ------------------------------------- |
| Opening, fixed           | Forest edge; broken suburbs/streets | Natural color, draining as you go     |
| Labs, chosen or in order | Three lab towers                    | Shared dark interior, one accent each |
| Finale, fixed            | The buried datacenters              | Darkest; all three accents together   |

The forest edge is the existing ruins tileset: purple-grey stone with olive
growth.

## Proposed: The Three Labs

The three inspirations have signature colors that sit far apart, and each
suggests a different kind of place. A lab should differ from the others by more
than hue.

| Inspired by | Accent      | Interior                           | Light                  | Feel                         |
| ----------- | ----------- | ---------------------------------- | ---------------------- | ---------------------------- |
| OpenAI      | Teal green  | White and black, glossy, sparse    | Bright, flat, clinical | The brightest level in a run |
| Anthropic   | Clay orange | Cream, paper, wood, soft furniture | Warm, low, lamp-like   | Looks safe and is not        |
| DeepSeek    | Deep blue   | Dark steel, water, cooling pipes   | Dim, from below        | Flooded, and the darkest     |

The bright lab breaks the steady darkening for one level. Coming after dim
streets it should be a shock, and it makes the datacenters feel darker
afterward.

The accents above are remembered from the companies' branding, not measured. The
real values come from the reference boards.

## Proposed: Rules

1. **Lab colors are reserved.** Each lab has one pure, saturated hue that nature
   never uses. On the outskirts it appears only sun-bleached: a billboard, a
   wrecked robot. In its own lab it appears at full strength and emits light.
   The player learns that the color means danger before they reach its source.
2. **A lab's accent is its robots' accent.** This extends the existing rule that
   enemy accents are reserved and that enemy bullets carry their parent's accent
   ([Color Theory](color-theory.md#enemy-palettes)). A robot and its bullets
   show which lab built it.
3. **The hue shift flips along the way.** On the outskirts, ramps move toward
   warm highlights and purple shadows, as sunlight does. In the labs and below,
   highlights move toward the cool light instead, so the same stone reads as lit
   by something unnatural.
4. **Ramps are handed over between areas.** Each area keeps one or two ramps
   from the area before and introduces one or two. Stone becomes concrete
   becomes steel.
5. **Characters stay constant.** The world ends cold and dark, so warm skin and
   cloth read against every area. Signature colors still have to clear every
   area's palette and every lab accent.
6. **The outskirts start bright.** Greens sit high in value and saturation,
   which also leaves the lighting room to darken them.

## Known Clashes

- **Teal against foliage.** Zelda-style greens lean yellow, so the lab's teal
  must lean clearly toward blue.
- **Blue against what exists.** The prototype's cool electric light and one
  enemy bullet color are blue. Either the blue lab owns that light and the
  bullets move, or the lab's blue goes deeper, toward indigo.
- **Orange against fire and the heroes.** Warm characters blend into a warm lab,
  so that level's walls stay pale and low in saturation and characters stand out
  by value. Its lamp light should be pinker than firelight, so fire still reads
  as natural. The Knight's gold signature needs checking against the clay
  accent.

---

## The Ramp List

Count ramps by material, not by object: a knight's armor, a metal crate and an
iron grate can share one steel ramp. A ramp is drawn as 5 to 7 swatches.

| Group                        | Ramps | Examples                                    |
| ---------------------------- | ----- | ------------------------------------------- |
| Outskirts and city           | 6-8   | Stone, earth, wood, foliage, concrete, rust |
| Labs, shared                 | 4     | Concrete, steel, glass, cabling             |
| Labs, one accent each        | 3     | Teal, clay orange, deep blue                |
| Labs, own materials          | 3-6   | White panel; paper and wood; water          |
| Characters and props, shared | 4-5   | Metal, skin, cloth, bone                    |
| Unlit accents                | 2-3   | Player bullets, pickup glow                 |

The datacenters reuse the shared lab ramps and all three accents. Some rows
overlap (concrete, steel), so the total is nearer 20 than the sum.

### What the lighting adds

Lighting does not add ramps. It changes three things about each lit ramp:

- **Length.** A lit ramp needs colors darker and lighter than the art uses.
  These are generated between and beyond the drawn swatches and then adjusted.
- **A second version per colored light.** In Pigment this is a lighting variant.
  Each lab's light is one variant.
- **No shared swatches between lit ramps.** A color stands for one ramp, so dark
  shadows from two materials cannot converge on one color. Near-black is exempt:
  it is treated as outline and never lit. If the lookup tables are loaded per
  area, the rule applies within an area, not across the game.

Things that stay unlit, such as bullets, pickups and the HUD, need no lit ramp.

## From Reference Boards to Ramps

1. Collect a board per area, and one for the characters.
2. For each material on a board, sample three points: shadow, midtone and
   highlight. Picking by eye beats automatic extraction, because a photo holds
   thousands of colors.
3. Fit a ramp to the three points in Pigment and adjust its parameters.
4. Check the area's ramps together, then against the character ramps.
5. Export the tables the game reads: `just lighting-tables` runs Pigment's
   command-line tool on `art/palettes/forest-edge.pigment` and writes
   `assets/data/lighting/forest-edge/`, plus the `.gpl` to draw with in
   Aseprite.
6. Look at it in the game: `just run-lit`, F1, and pick "Forest edge (from
   Pigment)" in the lighting panel.

To do steps 5 and 6 continuously, run `just lit-live`. It starts the game on the
forest edge's tables and rebuilds them each time the project is saved in
Pigment; the game reads them again within a second, with no restart. A palette
the tool refuses (two ramps sharing a color) leaves the last good tables in
place and prints why.

### What Pigment may need

None of these has been checked against what Pigment does today.

- Ramps shared across several palettes, so each area is a palette that shares
  ramps with its neighbors.
- A check that no two lit ramps share a swatch.
- A contrast check of character ramps against each area's ramps.
- A view of all areas side by side.
- An export of lookup tables that runs from a command (Pigment issue 38). Step 5
  depends on it.

---

## Open Questions

1. **Names and logos.** The labs are inspired by real companies. Invented names
   and marks that keep only the colors and mood would avoid the legal risk of
   real marks on a commercial game's villains.
2. **Area count and order.** How many opening areas, and whether the player
   chooses the order of the labs or the route is fixed.
3. **The blue clash.** Which of the two fixes above to take.
4. **The bright lab.** Whether one level may break the steady darkening.
5. **What the old setting leaves behind.** The runic glow, the Runic Golem
   character and the four environment moods in the Creative Vision belong to the
   earlier setting. Each needs a replacement or a place in the new one.
6. **Tables per area.** The prototype can switch between table sets from its
   debug panel. Choosing the set by area, from level data, has not been built.
7. **The light's colors.** A colored light is a layer of the tables, made by
   Pigment's `--light` option from one color. The forest edge has one, the
   prototype's blue (`#6aa5d2`). Which lights each area has, and their colors,
   is undecided.
