# Planning an Area's Palette

What to decide before building the palette for a new area, and how each
area's palette relates to the ones around it. The
[World and Color Script](color-script.md) says what the run looks like as a
whole; [Color Theory and Palette Design](color-theory.md) says how to build
one ramp. This page sits between them: one area, planned as part of the set.

**Status:** Written 2026-12-01, after the forest edge's palette was fitted to
its reference board. The direction under "Decided" is the owner's. The
principles are a starting point and have been tested on one area only.

---

## Decided

- **The run gets darker as it goes**, as if the players were heading into
  the belly of the beast. Darker means a more ominous atmosphere. It does
  not have to mean lower brightness: an area can be bright and still be the
  most threatening place so far.
- **The ruins of the labs become more imposing.** The further in, the more
  the remains of the former AI labs dominate what is on screen.
- **Stone carries over across areas.** It is the material that ties the
  world together from the forest edge inward.

The owner is interested in one lab that is bright, something like a clean
room (2026-12-01). It is not settled, but it fits the first point above: see
[Bright and ominous](#bright-and-ominous).

## Plan the Set Before the Palette

Most of what makes an area's palette right is its place among the others.
Decide these for the area before sampling a single color.

### 1. Value comes first

Decide where the area sits between dark and light before choosing any hue.
The forest edge is high and bright: its grass runs up to the top of the
lightness range. Most later areas sit lower, so the run reads as a descent
even in greyscale.

A useful test: turn a screenshot of each area grey and put them in order. The
shape of the run should be visible: a descent, with any bright area standing
out as a deliberate break.

### 2. Saturation carries the story

The run goes from color that nature makes to color that machines emit. So,
area by area:

- the **environment** gets a little greyer, and
- the **light sources** get more saturated.

Plan this as one curve across all the areas, then fit each palette to its
point on the curve. An area fitted on its own will drift toward whatever
looks nicest alone.

### 3. Reserve hues across the whole game

Each lab owns one accent. Every earlier palette has to stay out of those
hues, or the accent means nothing when it arrives. In the forest edge the
ones to watch are the blue of the water and the teal in the shadows, which
sit near two of the labs' accents.

### 4. One temperature rule per area

The forest edge is warm light and cool shadow, as sunlight gives. An area lit
by screens is the reverse: cool light, and warm or neutral shadow. Flipping
this is the strongest single signal that the players are somewhere else, so
choose it on purpose for each area.

### 5. Dominant, secondary, accent

Pick three roles before picking colors, at roughly 60, 30 and 10 percent of
the screen.

| Area        | Dominant | Secondary       | Accent |
| ----------- | -------- | --------------- | ------ |
| Forest edge | Greens   | Stone and path  | Red    |

### 6. Carry a ramp over

Neighboring areas share a material, so the change between them feels like
one world. Stone is that material (see [below](#stone-across-the-run)).

### 7. Actors must read everywhere

Each character's signature color, and every enemy bullet, needs contrast
against the middle values of every area. Check this when each palette is
made, not at the end.

### 8. Judge colors in the room

A color looks different next to different neighbors: the same grey looks
warm on blue ground and cool on tan. Look at swatches in the game, in a room,
under light. The swatch strip alone misleads.

## Rules From the Lighting

- **Leave headroom above the brightest swatch** if the area's lights should
  brighten what they fall on. A swatch at the top of the range has nowhere
  to go, and a light there can only tint.
- **Tune light strength for the area.** A tint that suits a dark room is too
  strong for a bright one, and the other way round.
- **Set the ambient for the place.** The `ambient` field of a level is how
  dark it starts. It is the main control for making each area darker than
  the last without redrawing anything.

## Darker and More Imposing

The aim is atmosphere: each area more ominous than the last. Lowering the
ambient is one way and not the only one. These are the means, in rough order
of strength. They are proposals to try, not decided.

- **Lower key, harder contrast.** Early areas are mid-to-light with gentle
  steps. Later areas sit low, with a few bright things against large dark
  ones.
- **Bigger dark masses.** A wall that fills a third of the screen in one or
  two dark swatches is imposing. The same wall broken up by moss and
  highlights is picturesque.
- **Less of the sky's light.** Outdoors, shadows are blue because the sky
  fills them. Indoors and underground they go neutral, then black.
- **Light from the wrong place.** Sun and fire light from above and are
  warm. Screens and LEDs light from the side or below and are cold.
- **Nature retreats.** The share of the screen held by green falls area by
  area, and the share held by lab material rises.
- **Saturation only where something glows.** By the end, the only strong
  color on screen is emitted by a machine.

### Bright and ominous

A clean room is threatening in a different way from a dark cellar, and a
bright lab can use that. What makes brightness ominous:

- **Flat light with no source.** Even, cold light from everywhere, with few
  cast shadows. Nothing is hidden, and nothing is comfortable.
- **Almost no color.** White, pale grey and one reserved accent. After the
  greens of the outskirts, the absence is the shock.
- **Too clean.** Everything outside is overgrown and broken. A room that is
  intact and spotless says something is still maintaining it.
- **Nothing natural.** No plants, no wood, no dirt, no warm light.
- **Hard edges and repetition.** Identical panels and straight lines, where
  the outskirts had rubble and growth.
- **Enemies have nowhere to blend in, and neither do the players.**

Such an area also makes what follows feel darker. It needs care in two
places: characters and bullets must still read against white, and a bright
room leaves the lighting little headroom, so its lights would tint more than
they brighten.

## The Run as a Descent Into Nightmare

The owner's aim (2026-12-01): the game should feel progressively more like a
dark and creepy nightmare the closer the players get to the final boss.

A nightmare is not only dark. It is a familiar place going wrong. So the plan
below has a column for what is *wrong* in each area, and the wrongness grows
even where the brightness does not fall.

The owner read this section on 2026-12-01 and liked all of it, including the
clean room first among the labs, the final area as a forest made of machine,
and light that breathes. Treat it as the direction to develop. The details,
the ambient numbers above all, are still untested.

### The plan, area by area

Ambient is in ramp steps on the level (the forest edge is at -1). The numbers
are first guesses to try in the game.

| Area             | Brightness (ambient) | Environment color      | Light                         | What is wrong                                   |
| ---------------- | -------------------- | ---------------------- | ----------------------------- | ----------------------------------------------- |
| Forest edge      | Bright (-1)          | Full, natural          | Sun and fire                  | Nothing. This is the world to lose              |
| Suburbs, streets | Dimmer (-3)          | Faded, dusty           | Overcast; a few lamps         | Empty homes; the first bleached lab colors      |
| Clean-room lab   | Brightest (0)        | Almost none            | Flat, cold, from everywhere   | Spotless and maintained. By what?               |
| Warm lab         | Low (-5)             | Cream and wood, dulled | Lamps, low and pinkish        | Looks safe and is not                           |
| Flooded lab      | Dark (-7)            | Blue-black             | From below, through water     | The floor cannot be trusted                     |
| Datacenters      | Darkest (-9)         | None of its own        | Only what glows               | The building is alive                           |
| The final boss   | Black beyond reach   | None                   | The boss and the players only | The forest again, made of machine               |

The order of the three labs is undecided, and may be the players' choice. If
it is fixed, the clean room works best first: it is the sharpest break from
the streets, and the two labs after it then fall away into the dark.

### Ways to make it a nightmare

In rough order of when they enter the run.

- **Familiar things in the wrong place.** A swing set in a server hall. A
  church pew in a corridor. Cheap, and it starts in the suburbs.
- **Too much order, then too little.** The clean room repeats one panel
  perfectly. Deeper down the repetition starts to slip: a tile turned, a
  corridor that is a little too long.
- **Shadows take a color they should not have.** Outdoors, shadows are blue
  from the sky. Further in, the dark end of each ramp can lean toward the
  nearest lab's accent, so stone in shadow looks faintly sick. This is a
  change to the ramps' dark swatches only.
- **The light shrinks to what the players carry.** In the datacenters the
  ambient is so low that the room is seen only near a light: the players'
  shots, enemy fire, a screen. What is beyond is black.
- **Light that breathes.** Slow pulsing from the machines, in place of a
  fire's flicker. The planned flicker-reducing setting must cover it.
- **The machine grows like a plant.** Cables hang and root like vines; racks
  stand like trunks. The last area can repeat the forest edge's shapes, and
  its layout, in steel and cable. The players began in a forest that nature
  took back, and end in one the machine grew.
- **All three accents at once, where each used to mean one place.** Until
  the datacenters a lab's color told the players where they were. There the
  colors mix, and that reading stops working.
- **The world's own color is gone.** By the end the stone ramp is near-black
  and grey. Any color on screen is emitted, and it is aimed at the players.

### The watching screens

The owner's idea (2026-12-01): as the players get closer to the labs, TV
screens show eyes that follow the playable characters. The eyes take the hue
of the AI labs. Everything below the idea is a suggestion and is untested.

It suits the plan because a screen that watches is a familiar thing going
wrong, it needs no darkness, and it is the world reacting to the players
where most of the list above is set dressing.

**The conflict to design around.** A lab's accent is also its robots' accent,
and enemy bullets carry it
([World and Color Script](color-script.md)). An eye in the pure accent can
read as a threat or a bullet. Three ways to keep them apart:

- Only the iris takes the accent, a few pixels, and it moves slowly.
- Screens go on walls and room edges, out of the space bullets fly in.
- The eyes use a dulled step of the accent. The pure hue stays with robots
  and bullets.

**How it could grow across the run:**

| Area         | The eyes                                                          |
| ------------ | ----------------------------------------------------------------- |
| Suburbs      | One or two dead TVs. A grey eye opens after the players pass      |
| First lab    | Eyes in that lab's hue, following the players                     |
| Later labs   | More screens, each lab's eyes in its own hue                      |
| Datacenters  | All three hues at once; eyes split between the players in co-op   |
| Final boss   | See below                                                         |

Grey eyes in the suburbs keep the lab accents out of the earlier palettes.

**Undecided:**

- Whether the eyes only watch, or mean something in play, such as blinking
  before a wave of enemies.
- What the game needs to draw them: a placed screen that picks its frame
  from the direction to the nearest player. Not built.

### The final boss

The owner's idea (2026-12-01), not settled: the final boss might be a giant
eye in a box, which moves on power cables like tentacles. The cables should
mirror the roots of trees in the natural world. The rest of this section is
suggestion.

This joins the two motifs. The watching screens lead to the one great eye,
and the cables are the plan's "forest again, made of machine".

- **The box can be the last screen.** If it reads as a giant television or
  monitor, every watching TV on the way in was a smaller copy of it.
- **The players never see all of it.** The room is black beyond reach, lit
  by the boss and the players only. The eye gives light, and the cables fade
  into the dark.

**Ways to draw the mirror:**

- **Same outline, different material.** Redraw a forest edge root as cable:
  the same curve and fork, with even thickness, clamps and hard highlights
  where the root had bark.
- **Where roots grip, cables plug in.** Roots wrap stone in the forest.
  Cables end in sockets in the same stone, on the carried-over stone ramp.
- **Roots feed a tree; cables feed the eye.** Pulses of light travel along
  the cables toward the box, in the rhythm of the light that breathes.
- **A tree turned over.** Seen whole, the boss is an uprooted tree walking on
  what should be underground.

**Costs and risks:**

- **Moving cables are the expensive part.** Drawing long cables frame by
  frame is a lot of art. The usual answer is for the game to build each
  cable from a chain of small pieces that bend, so the art is one segment,
  one joint and one tip. Cables that do not move can be ordinary tiles.
- **Players must see which cables hurt.** One way: a resting cable is dark,
  and a cable about to strike lights up along its length first. The light
  is also the warning.

**Undecided:** the eye's color. It could cycle through the three lab accents,
or be a color seen nowhere else in the game, which would say the labs only
served it.

### What this asks of the palettes

- **The forest edge needs a root shape worth copying.** The mirror only works
  if the players remember the trees. Settle one distinct, repeated root
  shape in the forest edge tileset, so the cables can copy it.
- Each lab accent needs a dulled step for the watching eyes, if they are
  kept apart from robots and bullets that way.
- Each area's ramps need usable swatches at the *low* end of the ladder, not
  only the middle, because that is where the later areas live.
- The reserved accents must stay out of every earlier palette, or mixing
  them at the end means nothing.
- Characters and bullets are unlit and keep their colors, so they get
  stronger against the world as it drains. Check that they are not garish in
  the last areas.

## Stone Across the Run

Stone appears in every area, and it changes as the run goes in. Proposed:

| Stage          | Stone looks like                        | How it differs                         |
| -------------- | --------------------------------------- | -------------------------------------- |
| Forest edge    | Cream in sun, blue-grey in shade        | The starting point                     |
| Suburbs        | The same, weathered and dirtier         | Top swatch lower; less cream           |
| Labs           | Concrete and cut stone, cold            | Darker overall; highlights turn cool   |
| Under the labs | Near-black, lit only by what glows      | Lowest and greyest                     |

Lighting tables are made for each area, so "carrying over" does not mean
every area uses identical swatches. It means each area's Stone ramp is made
from the one before: keep its shadow end, lower and cool its light end.
Whether Pigment should share one ramp between projects, or each area keeps
its own copy, is undecided.

## What the Forest Edge Taught

The forest edge's palette was fitted on 2026-12-01. What happened is worth
keeping, because the next area will go the same way.

1. **Sampling gave colors that were too vivid.** Ramps fitted straight to the
   reference pictures looked like an arcade game in the room. Grass and
   canopy were cut by 28% in saturation, water by 30%, and that was right.
2. **A ramp between two far-apart hues goes through a third.** Stone fitted
   from blue-grey shadow to cream highlight passed through green and looked
   like sea-glass. Lowering the whole ramp's saturation fixed it.
3. **A saturation preset is too blunt.** Pigment's pastel preset greyed the
   grass and, at the same time, made the muted stone and white *more*
   colorful, because it replaces each ramp's own settings with one curve.
4. **Firelight at 40% was too strong for a bright room.** It turned stone
   peach and grass mustard. At 20% it reads as a glow.
5. **The default ambient is dusk.** At -4 the board's midday looked like
   evening. The clearing is at -1.

The palette as adopted, with each swatch's step on the 24-step lighting
ladder:

| Ramp   | Swatches | Steps               | Role                         |
| ------ | -------- | ------------------- | ---------------------------- |
| Grass  | 6        | 9 11 14 16 18 21    | Dominant                     |
| Canopy | 5        | 6 8 10 13 15        | Dominant, darker             |
| Stone  | 6        | 10 12 15 17 19 22   | Secondary; carried over      |
| Path   | 4        | 14 17 19 21         | Secondary                    |
| Wood   | 5        | 7 9 11 13 15        | Trunks, fallen leaves        |
| Water  | 5        | 10 13 16 19 21      | Ponds                        |
| White  | 4        | 16 19 21 23         | Man-made: turbine, plaster   |
| Red    | 4        | 9 12 14 17          | Accent: signs, rust          |

## Notes from Neverway

Neverway (Coldblood Inc., pixel art by Pedro Medeiros of Celeste) is a horror
life sim with a drained, near-monochrome look. These notes were taken on
2026-12-01 from previews and demo impressions, not from playing it, and no
source described its lighting or shaders. Treat them as ideas to test, not as
rules.

### What it does

- **A fixed palette, enforced by the engine.** Blues, purples, greens and
  greys are built into the engine, so the artist cannot change them.
  Medeiros says he normally starts limited and adds colors; here he did the
  reverse.
- **The palette came from one mockup**, inspired by Game Boy Color games. The
  same limits apply to the UI.
- **Near-monochrome, broken by a few vivid colors.** Reviewers describe it as
  "drab and muted, but streaked with neons". The bright highlights look
  uncanny because everything around them is drained.
- **One saturated feature per character.** The protagonist's glowing cyan
  eyes are what reviewers pick out.
- **Cute on purpose.** The cute style is there to heighten the horror, not
  only to contrast with it.
- **Glitches as horror.** Small glitches appear on characters' faces in
  conversation, and the UI shows noise and "corrupted data" warnings.
- **One complaint about readability.** A demo player found map icons hard to
  read at night, and said the world gets very dark.

### What Raven can take

- **The drained end of the run is safe ground.** The descent plan ends with
  "any color on screen is emitted, and it is aimed at the players". Neverway
  holds a look like that for a whole game.
- **Keep accents rare.** Its neons work because they cover very little of the
  screen. This backs the rule that the reserved lab accents stay out of every
  earlier palette.
- **Stay cute as it gets worse.** Round, friendly shapes for characters, and
  even for enemies in the late areas, may unsettle more than grotesque ones.
- **Glitches fit the AI labs.** Glitches on faces or the UI are wrongness
  that needs no darkness, and could join
  [Ways to make it a nightmare](#ways-to-make-it-a-nightmare). The planned
  flicker-reducing setting must cover them.
- **Draw the UI from the area's palette.** The HUD would then drain along
  with the world. Untried in Raven.
- **Darkness costs readability.** Neverway is a slow game and still drew the
  complaint. Raven is full of bullets, so the datacenters need the test in
  [Judge colors in the room](#8-judge-colors-in-the-room) more than any
  other area.

The main difference: Neverway has one palette for the whole game. Raven has
one per area, with stone carried across.

### Sources

- [Creative Bloq, on the engine and the palette](https://www.creativebloq.com/3d/video-game-design/why-this-indie-dev-built-its-own-game-engine-to-push-pixel-art-further)
- [Nintendo Life, preview](https://www.nintendolife.com/previews/feature-life-horror-and-a-bit-of-zelda-why-neverway-is-one-of-our-most-anticipated-games-of-2026)
- [RPGamer, demo impression](https://rpgamer.com/2026/04/neverway-demo-impression/)
- [RPGFan, prologue demo](https://www.rpgfan.com/2026/04/09/neverway-prologue-demo-from-farm-to-nightmare/)
- [Gaming Trend, demo preview](https://gamingtrend.com/previews/neverway-demo-preview/)
- [Hardcore Gamer, preview](https://hardcoregamer.com/preview-neverway/)

## Checklist for a New Area

1. Place the area on the run: darker than the one before, by how much?
2. Choose its temperature rule, and its dominant, secondary and accent.
3. List its materials. Mark which ramp it takes from the area before
   (stone, at least) and which are new.
4. Check the list against the reserved lab hues.
5. Collect the board, sample, and fit the ramps
   ([From Reference Boards to Ramps](color-script.md#from-reference-boards-to-ramps)).
6. Expect to mute the result. Look at it in a room in the game before
   judging it.
7. Set the area's ambient and the strength of its lights.
8. Check the characters and bullets against it.
9. Turn a screenshot grey and put it beside the other areas.
