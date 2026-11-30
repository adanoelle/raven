# Shader lighting: from spike to prototype

2026-11-29

The [shader direction](2026-11-24-shader-direction.md) entry ended with a
spike to run. This is what followed, and why
[ADR-0028](../decisions/0028-shader-resolved-palette-lighting.md) was
revised.

## What happened

1. **The spike ran on Linux.** Index-encoded placeholder art resolved
   through a table in one shader pass, matched a CPU reference pixel for
   pixel, and showed the rule that approach needs: no blending of any kind
   while indices are drawn.
2. **A palette from Pigment went into the spike**, with lights carried by
   actors. Two problems showed: bullets lost contrast on lit floor, and
   sprites outside a light nearly vanished.
3. **A prototype went into the game**, behind
   `RAVEN_ENABLE_SHADER_LIGHTING`. It dropped index-encoded art: the game
   draws in colour and the shader finds each pixel's ramp from its colour.
4. **The first tileset drawn for the game went in** (`ruins`), with rooms
   painted by a script to show it.
5. **Light was taken off the sprites.** Tiles are lit; players, enemies
   and bullets are drawn afterwards. That fixed both problems from step 2.
6. **Fires and bullet light.** Fires are placed in LDtk. Enemy bullets
   give a cool light that tints stone blue, by picking a second version of
   each ramp.
7. **A light buffer replaced the loop over lights**, removing the limit of
   32 and costing less.
8. **A check that runs without anyone looking** (`raven --check-lighting`)
   went into CI on Linux and Windows.

## What we learned

- **Colour lookup is enough.** It gives the same picture as index-encoded
  art wherever the art is on the palette, and leaves the art pipeline
  alone. The cost is that a colour stands for one ramp.
- **Lighting the environment only is a readability rule and a style at
  once.** Actors and projectiles stay at full colour over a floor that
  moves.
- **Test on the other driver before believing a shader.** The first run on
  Direct3D 12 drew the room black. The shader ignored one input, the
  translation dropped it, and the other input arrived with the wrong data.
  Nothing on Linux could have shown it.
- **The shader build has to fail loudly.** The first build script warned
  and carried on, which would have left a stale shader for one platform in
  the tree.
- **Research found one shipped game that lights along a palette ramp**, and
  none in this genre. The notes are on the branch `spike/shader-palette`
  under `reports/`.

## What is not known

- Whether SDL's `gpu` renderer exists on the Switch, and what the pass
  costs there.
- How it behaves on real Windows graphics hardware. Only the software
  adapter has run.
- What the ramps should be. Every lit colour so far is generated.

## Next

The revised ADR lists what blocks turning the flag on by default. The
first is authored ramps for the ruins tileset.
