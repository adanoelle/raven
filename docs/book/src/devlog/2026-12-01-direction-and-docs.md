# Lighting review, and the direction set

2026-12-01

Three pull requests merged today, the owner settled several open questions
about the game, and the book was brought up to date with both.

## What merged

1. **The lighting came through its review**
   ([#51](https://github.com/adanoelle/raven/pull/51)). The prototype from
   the [last entry](2026-11-29-shader-lighting-prototype.md) was reviewed and
   fixed:
   - Lights are gathered by a system (`light_system`), and fires are
     entities placed in LDtk.
   - The lookup tables are checked before the shader reads them, and every
     set is loaded once at start-up instead of on entering a room.
   - The game falls back to the unlit frame when the pass draws nothing,
     and uses the `gpu` renderer only where lighting works on graphics
     hardware.
   - The stand-in flames are drawn only in a lit room.
   - The development tools (the check, the benchmark, file watching) moved
     behind their own flag, `RAVEN_ENABLE_LIGHTING_TOOLS`, so they stay out
     of shipping builds.
   - A level field of the wrong type is reported instead of ignored.
   - CI builds and checks more of the lighting.

   The lighting is still behind `RAVEN_ENABLE_SHADER_LIGHTING`, off by
   default, and
   [ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md) is
   still "Proposed". The ADR now records that the game is to release lit on
   every platform, with no setting for players.
2. **Research on shader lighting for pixel roguelikes**
   ([#49](https://github.com/adanoelle/raven/pull/49)), kept in
   `docs/research/shader-lighting/`.
3. **Skin tone guidance**
   ([#50](https://github.com/adanoelle/raven/pull/50)), a section of
   [Color Theory and Palettes](../art/color-theory.md#skin-tones).

## What was decided

The owner's decisions, as given:

1. **The setting is definite:** a misaligned AI in a ruined neoliberal
   world. The [Creative Vision](../creative-vision.md) now says so, and the
   [World and Color Script](../art/color-script.md) is no longer a
   proposal about the setting.
2. **Forest edge art comes first.** The forest edge is the slice. How to
   organise and plan its Pigment palettes is to be discussed before the
   tiles are drawn.
3. **The labs are modelled on the big AI labs but not named after them.**
   Each gets an invented name and mark. The names are not written yet.
4. **Single player and co-op are both aims,** up to four players. No co-op
   code exists.
5. **The classes are to be revisited** in light of the narrative. Nothing
   is redesigned yet.
6. **An idea under consideration:** player weapons as sounds from guitars
   through hologram pedals. It belongs with the sonic identity, which is
   still undecided.
7. **Switch:** the owner is arranging Nintendo developer access. The port
   now matters for lighting, because the game releases lit on every
   platform.

The [Production Plan](../production-plan.md) has a new "Where Things
Stand" and a new list of what is still open.

## What the docs pass found

The book was audited against the code. The pages that had fallen behind
were mostly behind in the same three ways:

- **They described the lighting as a proposal.** It is built.
  [Rendering](../architecture/rendering.md) and
  [Tilemaps](../architecture/tilemaps.md) now describe it, including when a
  lighting build runs unlit.
- **They named `art/palettes/raven.gpl` and a 16–32 color budget.** A
  palette is a Pigment project, one per area so far, and the `.gpl` is
  written from it.
- **They described the earlier setting,** or told the artist to paint light
  into tiles. [Tileset Palette Design](../art/tileset-palette.md) carries a
  banner saying what on it no longer holds; it was not rewritten.

Nothing was deleted. A few files outside the book look obsolete and are
listed in the pull request for the owner to decide.

## Where this leaves things

The engine is ahead of the content. None of the art steps in Phase 0 of the
plan is finished, there is no music, and nobody but the owner has played a
build. The next work is the forest edge: its palettes, then its tiles.
