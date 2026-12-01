# Creative Vision

What Raven is, why it looks and sounds the way it does, and the pillars every
piece of work — code, art, or music — should serve. This page states
direction; the specifics live in the linked specs.

---

## The Game in Three Sentences

Raven is a pixel art action roguelike in the lineage of
[Blazing Beaks](https://blazingbeaks.com/): twin-stick combat through
handcrafted rooms, where the weapons worth having are the ones you take from
your enemies — and everything you take is trying to leave. Runs are short,
losses are fair, and mastery is visible. It is built from scratch in C++ on a
small, deliberate engine so the game can go wherever SDL goes.

## The World

A misaligned AI has wrecked the neoliberal world. The AI labs are shattered
and the AI now walks around in robot bodies. Human civilization is trying to
survive.

A run starts at the forest outskirts of a major city, where nature has
reclaimed stone churches and broken homes. Level by level the protagonists
move toward the heart of the city, through the towers of the old AI labs,
and down to the datacenters buried under them.

**The journey runs from color that nature makes to color that machines
emit.** At the start, color belongs to the world: leaves, moss and weathered
stone, lit by the sun. By the end the world has no color of its own, and the
only saturated things on screen are the ones that glow.

The arc of a run (detailed in the
[World and Color Script](art/color-script.md)):

| Stage              | Places                              | Look                                               |
| ------------------ | ----------------------------------- | -------------------------------------------------- |
| Outskirts          | Forest edge; broken suburbs/streets | Greens and warm greys; sun and fire                |
| The labs           | Three lab towers                    | A shared dark interior, one reserved accent each   |
| Under the labs     | The buried datacenters              | Darkest; lit only by screens and LEDs              |

The three labs are modelled on the big AI labs of our own world. They are
not named after them: each gets an invented name and mark, which are still
to be written.

The **forest edge is built first**. It is the area the vertical slice is
made of ([Production Plan](production-plan.md)).

This setting was decided on 2026-12-01 and replaces an earlier one (ruins of
a runic civilization and an alien threat). Pages that still show traces of
the earlier setting say so at the top.

## Players

Raven is playable **alone or in co-op, up to four players**. Both are aims
of the game, and neither is the "real" way to play. No co-op code exists
yet: the engine runs one player today.

## Design Pillars

Every feature, sprite, and track should be traceable to one of these.

### 1. Risk is the economy

The core loop is built on tempting, expiring power. Stolen weapons decay on a
timer; stabilizers make them permanent — unless the weapon is Legendary, in
which case the gamble never closes. Melee disarms an enemy instead of
killing it outright ([ADR-0008](decisions/0008-melee-disarm-over-death-drops.md)),
trading safety for reward. If a mechanic offers something for nothing, it
doesn't belong.

### 2. Readable chaos

The screen can be full of bullets and the player must never be confused. This
drives nearly every visual rule: the 480x270 canvas
([ADR-0003](decisions/0003-virtual-resolution-480x270.md)),
silhouette-first character design, black outlines on characters, the strict
color hierarchy (muted environments, saturated actors, glowing projectiles —
see [Color Theory](art/color-theory.md)), and the rule that a lab's
reserved accent belongs to its robots and their fire, never to scenery that
means nothing. Audio follows the same law:
every gameplay event has a distinct, immediate sound.

### 3. Tight and fair

Deaths must always feel like the player's fault. Game logic runs at a fixed
120 Hz ([ADR-0002](decisions/0002-fixed-timestep-120hz.md)) so dense bullet
patterns behave deterministically; input edges are never dropped;
invulnerability windows are generous and consistent. "It felt unfair" is a
bug report, even when the code is correct.

### 4. Short runs, rising intensity

A full run is a single sitting. Stages escalate in enemy density, pattern
complexity, and — deliberately — music tempo (see the
[Music Track List](music-track-list.md)). A player should sense how deep
they are with their eyes closed.

## Characters

Playable characters are **mechanical recipes plus a visual identity**. The
engine currently ships three classes: the **Brawler** (melee-forward: Ground
Slam, heavy knockback), the **Sharpshooter** (ranged precision: charged
piercing shots, Concussion Shot) and the **Knight** (fast and armored, with a
chained dash; see the [Knight page](art/characters/knight.md)).

> **Open (2026-12-01).** The classes are to be revisited in light of the
> setting above. These three were designed before it, and nothing here says
> yet who the protagonists are in a world wrecked by an AI. Until that is
> worked out, treat the roster as mechanics that work, not as a cast.

The constant is the design rule from the
[color system](art/color-theory.md): a closed roster of about five
characters, each owning one signature color, all verified readable in every
environment.

## Sound

The sonic direction is **deliberately still open** — three candidate
identities (chiptune, modern electronic, hybrid) are laid out in the
[Audio Specification](audio-spec.md) so the decision can be made with a
composer, not before one. What is already fixed:

- The *feel* targets per context: brooding title, confidence-building first
  area, escalating tension, triumphant payoff — specified per track in the
  [Music Track List](music-track-list.md).
- SFX are short, punchy, and functional first: they confirm hits, warn of
  danger, and never smear into noise (the engine dedupes and caps voices to
  guarantee it).

**An idea under consideration (2026-12-01):** the players' weapons are
sounds, made by guitars played through hologram pedals. It is not decided.
If it is taken up it settles much of the sonic identity at once, since
every shot the player fires would be a guitar sound, and it bears on who the
characters are.

## Touchstones

| Influence           | What we take from it                                    |
| ------------------- | ------------------------------------------------------- |
| Blazing Beaks       | The loop: twin-stick rooms, risk-reward item economy    |
| Nuclear Throne      | Intensity and escalation; chaos that stays readable     |
| Enter the Gungeon   | Weapon variety with strong individual identity          |
| Celeste             | Animation economy; emotional range on a small canvas    |
| Hyper Light Drifter | Atmosphere; a beautiful, wordless, ruined world         |
| Studio Ghibli       | Backgrounds: nature reclaiming, warmth inside ruin      |
| Zelda overworlds    | The outskirts' greens and greys                         |

## Where to Go Next

- **Artists** — the [Art Specification](art/art-spec.md) is the reference;
  the [Aseprite guide](art/art-aseprite-guide.md) is the workflow.
- **Musicians** — the [Music Track List](music-track-list.md) and
  [Audio Specification](audio-spec.md).
- **Developers** — the [Architecture Overview](architecture/overview.md).
- **The "why" behind any technical choice** — the
  [decision records](decisions/0001-cpp20-entt-sdl2.md), one page per
  decision.
