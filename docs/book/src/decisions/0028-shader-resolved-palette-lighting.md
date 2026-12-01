# 28. Shader-Resolved Palette and Lighting

Date: 2026-11-24, revised 2026-11-29 Status: Proposed

The first version of this record proposed drawing the world as
*(ramp, step)* index values and resolving them to colour in a shader
(option C below). A spike and then a prototype in the game followed. The
prototype reached the same look without index-encoded art, and this
revision proposes what it does instead (option E).
[What changed in this revision](#what-changed-in-this-revision) lists the
differences.

## Context

Raven draws with plain `SDL_Renderer`: one `SDL_RenderTexture` per sprite
into a 480x270 target, then one blit of that target to the window
([Rendering Pipeline](../architecture/rendering.md)). Custom shaders were
not available when the engine was written, and
[ADR-0012](0012-concussion-shot-vfx.md) chose its effect partly because it
needed none.

Raven requires SDL 3.4 ([ADR-0020](0020-bundled-dependency-fallback.md)
pins 3.4.12), which lets the 2D renderer run a custom fragment shader
through `SDL_CreateGPURenderState` and `SDL_SetGPURenderState`.

The art documents ask for things that are awkward without shaders:

- sky colour as "an ambient light tint" on shadows, and runic glow that
  comes "from within the stone" ([Tileset Palette](../art/tileset-palette.md));
- four environment moods from one set of sprites
  ([Creative Vision](../creative-vision.md));
- "muted environments, saturated actors, glowing projectiles", the colour
  hierarchy behind the Readable Chaos pillar
  ([Color Theory](../art/color-theory.md)).

The aims stated for the look since then: fires placed in rooms that glow
on the surfaces around them; light from bullets, pickups and effects; rooms
that differ in mood; a style that stands apart in the genre; and a cost
that can be measured and that a Switch can pay.

The question is whether Raven embraces shaders, and if so in what form.

## Options

### A. No shaders: baked sheets per environment

Every sprite sheet is recoloured for each environment at build time. The
renderer does not change.

- Works on every SDL backend, the Switch included.
- A copy of every sheet per environment, on disk and in memory.
- An environment is fixed per file. No light that changes within a room.

### B. No shaders: swap at load time or with palettised textures

Raven recolours textures on the CPU when a room loads, or uses indexed
textures and swaps their `SDL_Palette`.

- Works on every backend. One set of sheets on disk.
- Still one palette per texture at a time: no light that varies across the
  screen.

### C. Index-encoded art, resolved by one shader pass

Sprites and tiles are exported as *(ramp, step)* values, not colours, and
drawn into the 480x270 target as such. One full-screen shader turns each
pixel into a colour through a table, moved along its ramp by the light at
that pixel.

- Every pixel is exactly on the palette, by construction.
- The art pipeline changes: sheets must be exported as index data, and
  artists see final colours only in a preview or in the game.
- The index pass forbids what Raven's renderer does today. The spike
  found the rule: nearest sampling and no colour or alpha modulation while
  indices are drawn. A blended index is a different, valid, wrong index.

### D. Shaders per sprite and soft light at window resolution

Each sprite draws with its own shader state, and glow and gradients are
drawn at window resolution over the pixel art.

- The most atmospheric option and the least strict: colours leave the
  palette, and the 480x270 grid is no longer the whole picture.
- A shader state change per sprite.

### E. Art in colour, resolved by colour lookup (proposed)

The world is drawn in ordinary colour, as it is today. One full-screen
shader then looks each pixel's colour up in a table to find which ramp it
is on and at which step, moves it along that ramp by the light at that
pixel, and writes the new colour.

- The art pipeline does not change. Sheets stay as Aseprite exports them
  and look in the editor as they do in the game with no light.
- A colour that is not in the table is left as drawn. That is how bullets,
  the HUD and anything blended stay as they are, and it removes the index
  pass's rule: a blended pixel is merely not lit, never wrong.
- The same picture as C wherever the art is on the palette.
- Colours stand for their ramp, so two ramps cannot share a colour; see
  Consequences.

## Decision

**Proposed: option E.** The rule in one line, unchanged from the first
version: *the palette is the light*. The environment is never tinted or
multiplied. It moves along ramps, so every lit pixel is a palette colour.

### How a frame is drawn

1. Tiles are drawn into the 480x270 target in colour.
2. Lights are stamped into a **light buffer**, a second 480x270 target:
   each light is one square drawn with additive blending and a small
   shader that gives it a smooth falloff. The buffer's red channel is the
   light at each pixel in sixteenths of a ramp step; green is the part of
   it that is cool light.
3. The **resolve pass** draws the tile target into a second target through
   the lighting shader. For each pixel it finds *(ramp, step)* from the
   colour, adds the room's ambient shift and the light from the buffer,
   and reads the result from the table of ramps. Fractions of a step are
   dithered with an ordered 4x4 pattern.
4. Sprites, bullets and effects are drawn on top, in colour, unlit.
5. The HUD is drawn last.

### Rules

- **Light acts on the environment only.** Players, enemies, bullets and
  pickups keep their drawn colours, which keeps them readable against lit
  and unlit floor alike. Whether characters should take any light is open
  (question 2).
- **Things that are light are not lit.** A bullet or a flame is drawn in
  full colour and gives light to the tiles around it.
- **Light has a ceiling.** Where many lights overlap, the sum stops short
  of the top of the ramp, so a stream of bullets cannot bleach the floor
  under it.
- **Light has a colour only through the palette.** A cool light does not
  add blue. It picks a second version of each ramp, authored for that
  light. The shader dithers between the two versions.
- **Lights animate on simulated time**, so they hold still when the game
  is paused and repeat under replay ([ADR-0026](0026-record-and-replay-playtests.md)).
- **Flicker is small and slow by default.** Many small lights changing
  strength several times a second is a photosensitivity risk. A setting
  that reduces or stops it is to be added before release.

### The fallback

The shader needs SDL's `gpu` renderer. Where that cannot be created, Raven
creates the default renderer and draws the frame as in step 1, 4 and 5:
the art as drawn, with no light.

The same happens wherever lighting would not work well, so that a build
with lighting is never worse than one without:

- **The only GPU device is a software one** (Mesa's llvmpipe or lavapipe,
  Microsoft's WARP). The `gpu` renderer would draw the whole game on the
  CPU there, where the default renderer may have graphics hardware.
- **The player asked SDL for another render driver** with
  `SDL_RENDER_DRIVER`. Asking for `gpu` by name does the opposite: lighting
  runs even on a software device, which is how CI checks it.
- **The pass was built but does not draw.** SDL builds a shader's pipeline
  at the first draw and skips the draw silently if that fails, so the pass
  is run once at start-up and read back. If it drew nothing, the game goes
  back to the default renderer.
- **The lookup tables cannot be used**: a missing or malformed file, or a
  table that would send the shader outside the ramps. That table set is
  refused and its rooms run unlit.
- **A draw fails while the game runs.** The pass is given up for the rest
  of the run and the frame stays as drawn.

Unlit, a room is drawn exactly as a build without lighting draws it: a
placed fire shows nothing.

**Every room must read with no shader.** Nothing the player needs to know
is carried only by light, and a room's mood is first of all in how its
tiles are drawn. Light is added on top. This is a rule for drawing and
level design, and it is what makes the fallback cost nothing to build.

A fallback that computes the same lookup on the CPU is possible at this
resolution and has not been tried. It is not planned unless a platform
that matters turns out to lack the `gpu` renderer.

### What is not decided here

The build flag `RAVEN_ENABLE_SHADER_LIGHTING` stays off by default until
this record is accepted and the items under [Next steps](#next-steps) that
are marked as blocking are done. Effects the first version listed as
possible (palette drain on a decaying weapon, palette drift with depth, a
distortion ring, shader-drawn outlines) remain possible and are each their
own piece of work.

## What has been tried

**The spike** (`tools/shader_spike/` on the branch `spike/shader-palette`)
drew index-encoded placeholder art and resolved it, to test option C:

- The `gpu` renderer takes a custom fragment shader with extra textures,
  and the result matched a CPU reference on every pixel.
- On a renderer that is not `gpu`, `SDL_CreateGPURenderState` returns
  null. The ImGui overlay draws on the `gpu` renderer.
- A render state's extra textures are fixed when it is created.
- Fully dithered falloff was preferred to flat rings.
- Bullets lost contrast on brightly lit floor, and sprites outside a light
  nearly vanished in a dark room.

**The prototype** (in the game, behind the flag) does option E as
described above, with the first tileset drawn for the game:

- Fires placed in LDtk as `Fire` entities, and light from bullets. Enemy
  bullets give cool light.
- Lighting tiles only fixed both readability problems the spike found.
- The first version computed lights in a loop in the resolve shader, with
  a limit of 32. The light buffer replaced it: no limit, and cheaper.

**Cost**, measured with `just bench-lit` on a laptop with an Intel
integrated GPU, Release build. The figure is the time one more lighting
pass adds to a frame, lights included:

| Lights | Radius | One pass |
| -----: | -----: | -------: |
| 32     | 20 px  | 0.19 ms  |
| 300    | 20 px  | 0.29 ms  |
| 1000   | 20 px  | 0.65 ms  |
| 300    | 80 px  | 0.57 ms  |

A frame at 60 Hz is 16.7 ms. There is no measurement on slow hardware.

**Platforms**, checked by `raven --check-lighting`, which draws a room
unlit, with ambient light, and with a plain and a cool light, reads the
frames back and tests each:

| Driver                          | Where                | Result |
| ------------------------------- | -------------------- | ------ |
| Vulkan, Intel integrated GPU    | Development laptop   | Passes |
| Vulkan, Mesa software driver    | CI, Linux            | Passes |
| Direct3D 12, software adapter   | CI, Windows          | Passes |
| Metal                           | Nowhere              | Not run |

The two CI drivers produce the same frame, pixel for pixel. The laptop's
differs from them in 2 pixels of 129,600.

The Windows run found a fault that Linux could not show. The resolve
shader ignored one of its two inputs; the translation to Direct3D dropped
the unused input; the other then arrived holding the wrong data, and the
room was black. A shader's inputs must all be used. CI now runs the check
on both drivers.

## Consequences

**Positive:**

- One set of art serves every lighting condition, and artists draw and
  export exactly as before.
- Lighting cannot produce an off-palette colour.
- The colour hierarchy is structural: the environment takes light, actors
  and projectiles do not, so projectiles are the brightest things on
  screen by construction.
- The number of lights is not limited, and their cost is the area they
  cover.
- With the flag off, or with no `gpu` renderer, the game is as it was.

**Negative:**

- **A colour stands for one ramp.** If two materials share a colour, light
  moves both along the same ramp. The palette must give each lit material
  its own colours. The table also keeps 6 bits of each channel, so two
  palette colours closer than 4 levels in every channel are one colour to
  the shader.
- **Blended pixels are not lit.** A tile drawn with alpha modulation, as
  LDtk layer opacity does today, leaves the palette and is passed through
  unlit (question 3).
- **The ramps must be authored.** Each lit material needs its steps above
  and below the colours the art uses, and again for each coloured light.
  Today they are generated by a script as a first guess.
- A shader toolchain enters the repository: `shadercross`, pinned in the
  flake, three compiled formats committed as headers, and a CI job that
  fails when they are stale.
- Two render paths exist, lit and unlit, and rooms must be judged on both.
- The Switch port plan assumes plain `SDL_Renderer` and needs revising.

## Platform support

What SDL documents, researched 2026-11-24, with what has since been run:

| Platform           | `gpu` backend        | Requirement, as documented                         | Run |
| ------------------ | -------------------- | -------------------------------------------------- | --- |
| Windows            | Direct3D 12, Vulkan  | Windows 10+; D3D12 Feature Level 11_0, or Vulkan 1.0 | Direct3D 12 on a software adapter only |
| Linux, Steam Deck  | Vulkan               | Vulkan 1.0 plus a short list of common features    | Linux yes; Steam Deck no |
| macOS              | Metal                | macOS 10.14+; Apple Silicon or a "Mac2 family" Intel GPU | No |
| Nintendo Switch    | Vulkan               | Listed as supported in SDL's GPU documentation     | No |
| Nintendo Switch 2  | Not stated           | See below                                          | No |

- **There is no OpenGL path.** A machine with neither Vulkan nor Direct3D 12
  cannot run the `gpu` backend. In practice that is hardware from before
  about 2013, and some virtual machines. Such a machine gets the fallback.
- **Switch and Switch 2.** SDL's Switch page says both consoles are
  supported and that commercial games ship on the port. The port is a
  separate repository, free under the zlib licence to developers under
  Nintendo's NDA, and is obtained from its maintainer. SDL's GPU page names
  "Nintendo Switch" under the Vulkan backend. It does not name the
  Switch 2, and nothing public says whether the 2D renderer's shader calls
  work on either. It can only be confirmed under NDA.
- **macOS** is not a priority. The Metal shaders are compiled and
  committed, and have never run.

Sources: [SDL3 GPU category](https://wiki.libsdl.org/SDL3/CategoryGPU),
[SDL3 on Nintendo Switch](https://wiki.libsdl.org/SDL3/README-switch),
[SDL_SetGPURenderState](https://wiki.libsdl.org/SDL3/SDL_SetGPURenderState).

## Risks

### Could change the decision

- **The Switch.** Whether the `gpu` renderer and its shader calls exist on
  the Switch port is unknown, and so is the cost there. Research put the
  first version's pass at 1 to 4 ms on a handheld Switch at this
  resolution; that is an estimate from published fill rates, not a
  measurement, and it is for the loop the light buffer replaced. The
  fallback bounds the worst case: the Switch runs unlit.
- **Real graphics hardware on Windows.** Direct3D 12 has only run on the
  software adapter. Drivers differ.

### Cost time

- **Authoring ramps.** The look depends on ramps nobody has drawn yet, for
  every lit material and every coloured light.
- **Two paths to judge.** Every room has to be looked at lit and unlit.
- **Scope.** Shaders make many effects possible while the game is still
  pre-content.

### About the look

- **Readability.** Light changes the floor's contrast with bullets and
  characters. Lighting tiles only, the light ceiling, and a floor on how
  dark a room may be are the controls. The research found players dislike
  dark rooms in the one documented case in this genre.
- **Flicker.** See the rule above.
- **Dither grain.** Large flat fills show the dither pattern; textured
  tiles hide it. Ramps of 24 steps keep the grain fine.

## Going ahead before Nintendo developer access

Decided 2026-11-24 and unchanged: the work does not wait for the Switch
answer. Developer access has no known timeline, desktop and the Steam Deck
ship first, and the worst case is bounded by the fallback. Developer access
is applied for now, so the answer arrives while the work is in progress
([Switch Port Plan](../guide/switch-port-plan.md), step 3).

## Open questions

1. Do the `gpu` renderer and its shader calls work on the Switch and
   Switch 2 ports of SDL3, and what does the pass cost there? (Under NDA.)
2. Do characters take light? Today they take none. Options tried only in
   the spike: none, ambient only, or full. (raven #38)
3. What does LDtk layer opacity mean when tiles are lit? A faded tile
   leaves the palette and goes unlit. Either opacity is dropped for lit
   layers, or faded layers are drawn after the resolve. (raven #35)
4. How does a room say what its light is: ambient level, which coloured
   lights it uses, a floor on darkness? Per-level fields in LDtk are the
   likely place.
5. What is the ramp format an artist edits, and does Pigment produce it?
   The tables are built from one image of ramps and one colour-to-ramp
   image; the first could be drawn by hand.
6. What is the oldest desktop hardware Raven should support, given there
   is no OpenGL path?

## Next steps

Blocking before the flag is on by default:

1. Ramps authored for the ruins tileset and for the cool light, replacing
   the generated ones.
2. A run on real Windows graphics hardware.
3. Questions 2, 3 and 4 answered.
4. The setting that reduces flicker.
5. Every shipped room checked on the fallback.

Not blocking:

- A measurement on slow hardware.
- Light from pickups, effects and power-ups.
- The Switch answer, and the CPU fallback if it is needed.
- macOS.

Before release:

- **Lighting runs on every platform the game ships on.** The game is meant
  to be played lit, always. The unlit fallback keeps a machine from showing
  a broken frame; it is not a state to ship a platform in. Each platform
  needs a run on its own graphics hardware, and one where the `gpu`
  renderer is missing needs another way to light the frame, such as the
  CPU lookup under [The fallback](#the-fallback). This makes the Switch
  answer and macOS, listed above as not blocking the flag, blocking for the
  release of those platforms.
- **No player setting turns lighting off.** Switching it off is for
  development: the debug overlay, which release builds leave out.

## Development tools

What is used to work on the lighting is behind a second flag,
`RAVEN_ENABLE_LIGHTING_TOOLS`, on for debug builds and off for release
builds as the debug overlay is: `--check-lighting` and `--bench-lighting`,
tables and mockups read again when their files change, and the
`RAVEN_START_ROOM`, `RAVEN_MOCKUP` and `RAVEN_LIGHTING_TABLES` environment
variables. A release build with lighting has none of them.

## What changed in this revision

- **The proposal moved from option C to option E.** Art stays in colour
  and the shader finds the ramp from the colour. Index-encoded sheets, the
  index pass and its drawing rules are no longer needed, and Raven's build
  does not depend on a Pigment export. Pigment's part becomes authoring
  ramps (question 5).
- **Light acts on tiles only.** The first version lit the whole world and
  kept projectiles apart in an emissive pass.
- **Lights go through a light buffer**, which the first version described
  as "a second low-resolution texture" without saying how it was filled.
- **Coloured light** is a second set of ramps, not a tint.
- **Environments as rows of the table and cross-fades between them are
  not built.** A room's mood is its ambient level and its lights for now
  (question 4).
- **The fallback is the unlit game**, not a CPU resolve. With art in
  colour there is nothing to resolve when the shader is absent.
- The first version's first step, the spike, is done; its findings are
  under [What has been tried](#what-has-been-tried).
