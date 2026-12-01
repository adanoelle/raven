# Color Theory and Palette Design

Design notes for Raven's color palette system. The goal is instant visual readability
in a fast-paced 4-player bullet hell at 480x270 resolution.

---

## Design Principles

1. **Readability first.** Every element must be identifiable at a glance during
   chaotic combat. Color is the fastest visual signal the brain processes.
2. **Layered contrast.** Background, characters, enemies, and projectiles each occupy
   a distinct saturation/value band so they never collapse into each other.
3. **Closed palette system.** Five fixed player characters, a finite set of enemy
   types, and a known set of level palettes. Every color combination can be tested
   and verified by hand.

---

## Visual Hierarchy

Four visual layers, separated by saturation and outline treatment:

| Layer             | Saturation | Value    | Outline        | Role                |
| ----------------- | ---------- | -------- | -------------- | ------------------- |
| Tilesets          | Low        | Mid      | None           | Receding background |
| Player characters | High (sig) | Mid-high | Black exterior | Primary focus       |
| Enemies           | High (acc) | Mid-dark | Black exterior | Threat recognition  |
| Projectiles / VFX | High       | High     | None / glow    | Immediate danger    |

- **Tilesets** use muted, desaturated tones so they sit behind everything else.
  Inspired by Zelda and Studio Ghibli ruins aesthetics.
- **Player characters** have one high-saturation **signature color** (hair) on an
  otherwise muted body. The signature is the identification anchor.
- **Enemies** use reserved **accent colors** that are never shared with player
  signatures. Each enemy type has a consistent accent.
- **Projectiles** are pure color with no black outline, visually separating them from
  outlined entities (characters and enemies).

---

## Outline Conventions

Outlines reinforce the visual hierarchy and separate sprites from backgrounds.

- **Exterior outline:** Solid black (or near-black) on all player characters and
  enemies. This guarantees separation against any background palette.
- **Interior detail lines:** Dark shades of adjacent colors rather than black. For
  example, dark amber for hair detail, dark burgundy for armor edges. This keeps
  characters feeling cohesive internally while maintaining the hard exterior shell.
- **Projectiles:** No black outline. Projectiles use glow, pulse, or raw saturated
  color. The absence of outline is itself a visual signal — it tells the player "this
  is not a character, this is energy."
- **Tilesets:** No outline. Muted edges that blend into each other. The background
  should feel like a continuous surface, not a grid of outlined boxes.

---

## Color Ramps

A ramp is a sequence of colors arranged by brightness, used to shade a single
material or surface. Ramps are the building blocks of the entire palette — every
material, character, and enemy is rendered using one or more ramps.

See [Tileset Palette Design](tileset-palette.md) for detailed per-material ramps and
level-specific palette variants.

### Hue Shifting

The most important technique for pixel art ramps. A "straight ramp" that only changes
brightness looks flat and lifeless. A good ramp **shifts the hue** as it transitions
from dark to light:

- **Shadows → cooler** (shift toward blue/purple), slightly desaturated.
- **Highlights → warmer** (shift toward yellow/amber).
- Start with **~20 degrees of hue shift per step** and adjust by feel.

This mimics natural light behavior: shadows pick up cool ambient (sky) light, lit
surfaces pick up warm direct (sun) light.

### Saturation Curve

- **Peaks in midtones.** The middle swatches of a ramp carry the most color.
- Darkest and lightest swatches are less saturated.
- At extremes, different ramps approach each other — deep shadows across stone,
  foliage, and earth sit at similar dark values, which creates natural
  cohesion. **They must not share a swatch.** The lighting finds a pixel's
  ramp from its color, so one color cannot belong to two lit ramps, and
  `pigment table` refuses such a palette. The exception is near-black
  (below lightness 0.15), which counts as outline and is never lit.

### Brightness Progression

- Increases steadily from dark to light.
- Larger steps at the dark end, smaller steps approaching highlights.
- Avoid starting at absolute 0 (pure black) unless intentional.

### Ramp Size

- **4 to 6 swatches** a ramp, the figure in
  [Working with Pigment](working-with-pigment.md#drawing-for-lit-art): toward
  4 for simple materials (earth, wood, skin), toward 6 for primary ones
  (stone, vegetation, armor).
- Fewer is usually better — the constraint forces cohesion.
- These are the swatches you draw with. For lighting, the tables stretch each
  ramp to 24 steps, and light moves a pixel along those; you do not draw the
  steps in between.

### Gamut Masking

Pick 2-3 key hues, connect them on the color wheel to form a triangle. Constrain the
palette to colors inside that shape. Everything automatically feels cohesive.
Different levels can use different gamut masks while sharing overlapping materials
(stone, earth) for continuity.

---

## Tileset Palettes

The world is a city wrecked by a misaligned AI, from its overgrown outskirts
to the datacenters under its labs. The
[World and Color Script](color-script.md) sets how color changes over a run
and which ramps that takes; it is the page to follow for area palettes.
[Planning an Area's Palette](area-palettes.md) lists what to decide before
building one.

[Tileset Palette Design](tileset-palette.md) has older notes on material
ramps. It predates the setting and the lighting, and says so at its top.

---

## Player Character Palettes

### Constraints

- **5 fixed characters** (4 initial + 1 unlockable). Up to 4 on screen at once.
- Each character has a distinct **silhouette** (class-based body shape) and a
  distinct **signature color** (vibrant hair).
- Silhouette and color are redundant identification signals — either one alone is
  sufficient to identify the character.
- Signature colors must be mutually distinct across all five characters.
- Signature colors must not overlap with any enemy accent color.
- Signature colors must read against every level palette (dark, forest, daylight).

### Sprite Budget

Characters use a 24x24 body on a 32x32 canvas. The 4px margin on each side
accommodates overflow for hair, weapons, shoulder armor, and effects.

At 24x24, each character has roughly 6-10 colors:

| Element          | Colors | Purpose                                   |
| ---------------- | ------ | ----------------------------------------- |
| Hair (signature) | 2-3    | Base, highlight, shadow. Identity anchor. |
| Skin             | 2      | Base, shadow. Face is only a few pixels.  |
| Armor / clothing | 2-3    | Base, highlight, shadow. Class identity.  |
| Undersuit / fill | 1      | Dark neutral in armor gaps and joints.    |
| Exterior outline | 1      | Black. Non-negotiable.                    |

### Skin Tones

Skin is a material like any other. Each human character gets **their own skin
ramp**, fitted in [Pigment](pigment.md) from reference for that character and
adjusted by eye. Two swatches are drawn at this size (base and shadow); the ramp
holds 3-4 so there is a highlight to reach for in portraits and larger art.

Which characters have which skin is a casting decision, made per character.
Nothing here ranks tones or makes one the default.

**One ramp per character, not one ramp shared by all.** A single ramp running
from deep to fair, with each character taking a few neighboring swatches, looks
economical and is wrong for two reasons:

- **Skin varies in hue as well as lightness**, and the two vary independently
  ([Thong et al. 2023](https://arxiv.org/pdf/2309.05148)). One shared ramp gives
  every character the same undertone at a given lightness.
- **Light moves a color along its ramp.** Under the palette lighting in
  [ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md), a lit color
  is replaced by a lighter or darker color of the same ramp. Characters take no
  light today, and whether they should is an open question in that ADR. If they
  ever do, a shared ramp would draw a character in another character's skin
  whenever they stood near a fire or in shadow. Separate ramps keep that option
  open.

**Guidelines for building a skin ramp:**

- **Value does most of the work.** A face is a few pixels. Next to each other,
  characters are told apart by how light or dark the skin is far more than by
  its hue. Hue still matters for the shadow swatch, which is where a ramp looks
  alive or dead.
- **Keep dark skin saturated.** The common failure is a dark skin ramp that
  reads grey or ashy. Move its shadow towards deep red or purple and keep the
  chroma up; do not darken towards black. The darkest skin swatch must stay
  clearly lighter than the near-black outline, or the face disappears into it.
- **Keep light skin off white.** Its highlight has to stay darker and warmer
  than the white panels of the brightest lab.
- **Stay clear of the reserved colors.** Skin sits near orange, as do firelight
  and one lab's accent ([World and Color Script](color-script.md)). Skin stays
  well below those in saturation, so it never reads as something that glows.
- **Spend colors on it.** A palette built without darker skin in mind will not
  have the swatches. Shovel Knight held itself to the NES palette and still
  added colors to it, one of them so the cast could include darker skin
  ([Yacht Club Games](https://www.yachtclubgames.com/blog/breaking-the-nes/)).

**Checks.** Each skin ramp is looked at against every area's palette, the
darkest and the brightest above all. The world ends cold and dark, and players
of other games have complained of dark-skinned characters that nearly vanish in
dim scenes
([Kotaku](https://kotaku.com/love-and-deepspace-dark-skinned-lighting-invisible-2000640537)).
Skin ramps are part of [Palette Verification](#palette-verification).

### Roster (WIP)

| Character   | Class   | Silhouette        | Signature Color | Status  |
| ----------- | ------- | ----------------- | --------------- | ------- |
| Knight      | Knight  | Medium, pauldrons | Gold / blonde   | WIP     |
| (TBD)       | Rogue   | Small, compact    | TBD             | Planned |
| (TBD)       | Brawler | Large, heavy      | TBD             | Planned |
| (TBD)       | TBD     | TBD               | TBD             | Planned |
| Runic Golem | Golem   | Blocky, angular   | Runic glow      | From the earlier setting; to be replaced |

The roster is open: the classes are to be revisited in light of the setting
([Creative Vision](../creative-vision.md#characters)).

---

## Enemy Palettes

Enemies are the AI's robot bodies — visually distinct from the overgrown and
ruined world they walk through. A robot's accent is the reserved color of
the lab that built it ([World and Color Script](color-script.md)).

### Design Language

- **Silhouette:** Sleek, alien geometry. Contrasts with the organic forms of player
  characters and the angular-but-ancient forms of the runic environment.
- **Base:** Saturated blacks and dark metallics.
- **Accent colors:** Vibrant, saturated hues for eyes, energy cores, and laser
  sources. Each enemy type has a consistent accent that identifies it.
- **Accent colors are reserved.** No player signature color may duplicate an enemy
  accent.

### Bullet Color Rules

- Enemy projectiles carry their parent enemy's accent color. A red-accented enemy
  fires red bullets. This teaches players to associate colors with threat types.
- Player projectiles use a separate color space from enemy accents.

---

## Stolen Weapon Mechanic

Players can steal weapons from enemies. When a stolen weapon fires, the projectiles
must read as "friendly" despite originating from an enemy weapon design.

### Approaches Under Consideration

1. **Color shift on pickup:** Projectiles swap to the player's signature color. Clear
   identification, but loses the visual link to the enemy weapon's origin.
2. **Outline / trail recolor:** Keep the enemy's core projectile color, add the
   player's signature as an outline or particle trail. Preserves both identities.
3. **Player aura wrapper:** Projectiles keep enemy color but gain a universal
   "friendly" modifier (white core, consistent trail) shared by all player-fired
   projectiles.

The fixed character roster makes any of these approaches viable — all color
combinations are known at design time and can be verified.

The **Runic Golem** may handle stolen weapons differently from human characters,
potentially absorbing and reinterpreting weapons through the runic visual language.
(TBD)

---

## Palette Verification

Because the palette system is closed (5 characters, N enemies, L levels), every
combination can be checked:

- [ ] Each character signature reads against every level palette
- [ ] Each character signature is distinct from every other character
- [ ] Each character signature is distinct from every enemy accent
- [ ] Each skin ramp reads against every level palette, darkest and brightest
- [ ] Each skin ramp's darkest swatch is clearly lighter than the outline
- [ ] No skin swatch is as saturated as a lab accent or a light's color
- [ ] Enemy accents are distinct from environmental runic glow
- [ ] Stolen weapon projectiles are distinguishable from enemy projectiles
- [ ] All 4-player combinations maintain readability at 480x270

---

## Tools for Palette Experimentation

> **Pigment is the palette tool (2026-12-01).** Raven's ramps are built in
> [Pigment](pigment.md), and the working method is in
> [Working with Pigment](working-with-pigment.md). The tools and workflow
> below are the survey from before Pigment existed; they remain useful for
> study, not as the route colors take into the game.

### Aseprite (Primary — Already in Use)

Aseprite is the primary sprite editor and has built-in palette tools:

- **Sort & Gradients → Gradient by Hue** generates smooth hue-shifted ramps between
  two selected colors.
- **Shift+scroll** over the palette adjusts the hue of the selected color without
  changing brightness or saturation — useful for quick hue exploration.
- Community extensions for deeper ramp control:
  - **Rampart** — generates ramps between two colors directly in the palette panel
    (sudo-whoami.itch.io/rampart).
  - **Super Color Picker** — generates harmonized ramps from a selected color
    (fbepyon.itch.io/super-color-picker-for-aseprite).
  - **Color Ramp Sort** — sorts existing palettes into ramp order
    (github.com/matsagad/color-ramp-sort).

### Dedicated Palette Tools

For rapid experimentation before bringing colors into Aseprite:

- **Lightcube** (lightcube.art, Steam) — pixel art editor with graph-based
  hue/saturation/brightness curve editors for per-step ramp control. The most
  fine-grained GUI tool available for building hue-shifted ramps. Exports to .gpl
  (Aseprite-compatible). Actively maintained (last update Aug 2025). Paid app,
  Windows only.
- **Lospec Palette List** (lospec.com/palette-list) — database of 4100+ pixel art
  palettes, filterable by color count and tag. Essential for studying how other
  artists structure ramps. Also has a palette analyzer and gradient generator.
  Downloads in .gpl and .pal formats.
- **FettePalette** (github.com/meodai/fettepalette) — JavaScript library with the
  most powerful parametric HSV curve engine available. First-class hue shift control,
  configurable saturation/lightness bounds, multiple curve methods. Requires writing
  code — not a GUI tool — but offers the deepest control for scripted palette
  pipelines.
- **CoMiGo's Palette Generator** (comigo.itch.io/palettes) — uses LCH perceptual
  color model for lightness/chroma/hue control. Cross-platform (browser + desktop).
  Good for perceptually uniform palettes. No .gpl/.pal export (hex codes only).
  Dormant since 2021 but stable.

### Tools We Evaluated and Moved Away From

- **KPal** (github.com/krush62/KPal) — had the best feature set on paper (HSV ramp
  curves, ramp linking, .gpl/.pal export), but development stopped in December 2023.
  A crash bug when adding ramps (the core action) was reported in April 2025 with no
  maintainer response. Windows only. Not recommended.
- **HSV Palette Generator** (njine.itch.io/hsv-palette-generator) — too limited.
  Only generates a single 5-color ramp with basic HSV sliders. PNG export only.

### Workflow

1. **Explore** in Lightcube or FettePalette to find ramp directions — experiment with
   hue shift angles and saturation curves.
2. **Study** existing palettes on Lospec for reference and inspiration.
3. **Export** promising palettes as .gpl files.
4. **Import** into Aseprite and test against actual sprites and tile mockups.
5. **Iterate** in Aseprite using Shift+scroll, Rampart, and the gradient tools to
   refine.
6. **Verify** using the palette checklist above.

---

## References

- [Slynyrd — Pixelblog 1: Color Palettes](https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes)
  — foundational tutorial on ramps, hue shifting, and HSB-based palette construction.
  Covers the "Mondo" palette structure (9 swatches per ramp, 8 ramps at 45-degree
  intervals).
- [Pixel Parmesan — Color Theory for Pixel Artists](https://pixelparmesan.com/blog/color-theory-for-pixel-artists-its-all-relative)
  — deeper theory on color relativity, gamut masking, and why rigid formulas are less
  important than observation and intentionality.
- [Thong et al. — Beyond Skin Tone: A Multidimensional Measure of Apparent Skin Color](https://arxiv.org/pdf/2309.05148)
  — why skin color needs hue as well as lightness to describe it.
- [Yacht Club Games — Breaking the NES](https://www.yachtclubgames.com/blog/breaking-the-nes/)
  — where Shovel Knight went beyond the NES palette, and why.
- [Lospec — Hue Shifting Tutorials](https://lospec.com/pixel-art-tutorials/tags/hueshifting)
  — community tutorials on hue shifting techniques.
