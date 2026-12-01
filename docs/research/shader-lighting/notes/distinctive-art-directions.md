# Distinctive art directions in 2D pixel-art games: lighting, shaders and colour treatment

Researcher's note on evidence quality. Each finding is tagged:

- **[DEV]** a developer's own statement (interview, dev blog, postmortem).
- **[GUIDE]** published design or accessibility guidance.
- **[CRITIC]** a reviewer or journalist.
- **[PLAYER]** forum or community posts (anecdotal).
- **(opened)** I read the page itself. **(snippet)** the claim comes only from a search-result summary of that page and was not opened; treat as lower confidence and verify before quoting.

Research was run in November 2026. Many of the games on the assigned list could not be sourced within the budget; they are listed under Gaps rather than filled in from memory.

## 1. What are the common visual traits of the top-down pixel-art roguelike shooter genre, and what reads as generic?

### Takeaway
I found no source that systematically describes the genre's shared look; the sourced signal is weaker and more general: critics describe pixel-art roguelikes as so common they are a cliché, and praise games in the genre for gameplay rather than for a distinctive look. The specific trait list in the brief (flat even lighting, saturated bullets, dark outlines) is not confirmed by any source I found and remains an unverified hypothesis.

### Cited Findings
- [CRITIC] GameSpot's Wizard of Legend review frames the field as saturated: "Roguelike pixel-art games are so common that it almost feels like a cliché," and credits the game with standing out through fast gameplay, not visuals. (snippet) — [GameSpot](https://Gamespot.com/reviews/wizard-of-legend-review-fast-paced-action/1900-6416917/)
- [CRITIC] Well Played argues roguelike RPGs are "becoming a saturated market" and that gorgeous pixel art is now common across indie and AA games. (snippet) — [Well Played](https://www.well-played.com.au/?p=397939)
- [CRITIC] Gaming Bible on Dragon is Dead: "Flashy, gorgeous pixel art hides a lacklustre roguelike" (5/10), i.e. good pixel art alone is not treated as a differentiator. (snippet) — [Gaming Bible](https://www.gamingbible.com/reviews/dragon-is-dead-review-292794-20250701)
- [CRITIC] Windows Central's pre-release interview characterised Enter the Gungeon as a bullet-hell shooter with "lots of cheerful colors". (snippet) — [Windows Central](https://www.windowscentral.com/enter-gungeon-interview)
- [DEV] Enter the Gungeon's hit detection is pixel perfect with custom per-projectile offsets, so that things that look like they hit actually hit (a readability-through-honesty convention). (snippet) — [Game Developer Q&A](https://gamedeveloper.com/design/q-a-the-guns-and-dungeons-of-i-enter-the-gungeon-i-)
- [CRITIC] A review describes Gungeon's bullets as "a wall of pink and blue rounds", which supports (weakly) that the genre's bullets are saturated, distinctly coloured shapes. (snippet) — [GameGeeker](https://gamegeeker.com/games/enter-the-gungeon-311690/review)
- [PLAYER] Vampire-Survivors-likes are criticised for effect clutter rather than blandness: players complain of "the screen buried in weapon effects" and ask for an opacity slider or per-weapon effect toggle; a commenter recalls the developer declining an opacity slider (secondhand, 2024, unverified). (snippet) — [Steam discussion](https://steamcommunity.com/app/1794680/discussions/0/4631482569784862180)
- [GUIDE] An accessibility database notes Vampire Survivors lets players disable flashing effects but the screen is still full of bright and dark pulsating areas late-game. (snippet) — [Family Gaming Database](https://www.familygamingdatabase.com/accessibility/Vampire+Survivors)
- [PLAYER] Soulstone Survivors ships a "Special Effects Visibility" slider in graphics settings. (snippet) — [Steam discussion](https://steamcommunity.com/app/2066020/discussions/0/3591086730691827584)
- [DEV] The Gungeon creators, at the game's 10th anniversary, said of the modern roguelike: "We're seeing it mutate to the version of itself that popularity obfuscates" (headline only; article body could not be retrieved, so what they meant visually, if anything, is unknown). — [PC Gamer](https://pcgamer.com/games/roguelike/as-enter-the-gungeon-celebrates-its-10th-anniversary-its-creators-have-some-choice-words-for-the-modern-roguelike-were-seeing-it-mutate-to-the-version-of-itself-that-popularity-obfuscates)

### Inferences
- Critics' complaint is about sameness of the category ("pixel-art roguelike" as a cliché), not a named list of visual faults. A game that only executes competent pixel art is, on this evidence, not credited for its look.
- The two failure modes that do have evidence behind them are opposite ends: indistinct (category cliché) and overloaded (survivors-like effect clutter). A lighting-led identity has to avoid the second while escaping the first.
- Researcher's own observation, not sourced: the genre exemplars named in the brief are commonly unlit or lightly lit sprites with bright projectile sprites drawn on top. I could not find a source stating this, so it should be presented as the team's own observation from screenshots, not as a cited fact.

### Gaps
- No sourced description of the visual conventions of Nuclear Throne, Blazing Beaks, Archvale, Tiny Rogues, Soul Knight or Neon Abyss was found. A search for Nuclear Throne's artist (Paul Veer) returned credits only, nothing on flat colour or lighting choices.
- No interview with Enter the Gungeon's artist on lighting, bloom or bullet colour was found. "Gungeon's bloom-heavy moments" is unverified.
- No critic or player source was found that calls a specific twin-stick roguelike's visuals generic or indistinguishable in so many words.
- A screenshot survey of the genre (average luminance, bullet hue, outline usage) would answer this better than text sources and was outside what search tools can do.

## 2. Which pixel-art games are singled out for a look tied to light or colour, and what creates it?

### Takeaway
The best-sourced cases share one pattern: hand-authored pixel art fed into a real lighting or compositing pipeline (hand-painted normal/bump maps, layered compositing, post-processing), with a rule that the result must still read as pixel art. The alternative, equally well-sourced route is a hard constraint enforced in post (Obra Dinn's 1-bit dither, Hyper Light Drifter's 480x270 canvas and colour-first direction).

### Cited Findings

**Animal Well (Shared Memory)**
- [DEV] Billy Basso: "Animal Well is rendered in many different layers that all get composited together in fairly complicated ways." (opened) — [PlayStation Blog, 20 Jul 2022](https://blog.playstation.com/?p=367113)
- [DEV] Sprites use normal maps so that a light "illuminates it differently based on what direction the light is coming from"; background shapes are lit by light sources in front of them; some backgrounds are "implicit 3D geometry being raymarched, which then also feature raymarched reflections". (opened) — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- [DEV] A layer is "dedicated to constantly running a Navier Stokes fluid simulation", and "Special care is also taken to threshold the colors to fit in with the rest of the pixel art." (opened) — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- [DEV] Basso said the game originally looked like an NES game and he kept layering on rendering systems; a rim-light shader was added late in development. (snippet) — [Game Developer](https://gamedeveloper.com/design/why-animal-well-s-home-brewed-engine-was-key-to-its-success)
- No source found confirms a CRT or scanline treatment in Animal Well; the PlayStation Blog article does not mention one.

**Hyper Light Drifter (Heart Machine)**
- [DEV] Alex Preston on the palette: "With great care! I embrace color; bright, saturated, neon, muted, whatever works." and "I love to explore palettes to express a mood, feeling, theme." He attributes this to a painter/illustrator background. (opened) — [Game Developer, Road to the IGF, 19 Jan 2017](https://gamedeveloper.com/design/road-to-the-igf-heart-machine-s-i-hyper-light-drifter-i-)
- [DEV] Preston: "We were constrained by our resolution, 480x270, which creates some good rules." (opened) — [Game Developer](https://gamedeveloper.com/design/road-to-the-igf-heart-machine-s-i-hyper-light-drifter-i-)
- [DEV] Preston (translated from Japanese by the fetch tool, so wording is approximate): colour and silhouette were what he cared about most; "Contrast and atmosphere are very important, and they strongly shape first impressions"; dark colours were used to express an unreal feeling; "Even at low resolution, being easy to see and comfortable was the most important thing"; "Constraints lead to creative solutions". (opened, machine-translated) — [Automaton, 25 May 2017](https://automaton-media.com/articles/interviewsjp/20170525-47328/)
- [DEV] Preston: "For me colour and light matter a lot – so I think that's what makes it impactful." (snippet) — [PC Gamer preview](https://pcgamer.com/hyper-light-drifter-preview)

**Return of the Obra Dinn (Lucas Pope)**
- [DEV] Pope's motivation: he wanted a modern 3D game that looked like old 1-bit Mac games. (snippet) — [PlayStation Blog, 17 Oct 2019](https://blog.playstation.com/archive/2019/10/17/lucas-pope-on-return-of-the-obra-dinns-art-style)
- [CRITIC/secondary summaries of Pope's TIGSource devlog] The game renders internally in 8-bit greyscale and converts to 1-bit in post; it moved from Bayer to a blue-noise dither variant; dither flicker under camera motion was reduced by mapping the dither pattern onto a sphere for temporal stability. (snippet) — [Alan Zucconi, Shader Showcase](https://www.alanzucconi.com/?p=10365); [Game Developer on "dither-punk"](https://www.gamedeveloper.com/design/lucas-pope-and-the-rise-of-the-1-bit-dither-punk-aesthetic)

**Eastward (Pixpil)**
- [DEV] Tommo Zhou: Eastward is "a 3D game with a 2D perspective." Base art is drawn in Aseprite, split into layers, rebuilt in a 3D environment, and assets are "hand painted in the bump map one by one to ensure they have the correct lighting performance in-game". (opened) — [Game Developer, 11 Oct 2021](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures)
- [DEV] Zhou: the team uses "shader textures and lighting systems in our custom engine ... to help convey atmosphere", with "intricate fog layers and sunlight beams breaking through the landscape during dawn and dusk." (opened) — [Game Developer](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures)
- Conflict: sources name the engine differently (Gii in a Road to the IGF piece; a homebrew engine on the MOAI framework per Red Bull; "Maoi" in the 2021 interview). (snippet) — [Game Developer, Road to the IGF](https://www.gamedeveloper.com/disciplines/road-to-the-igf-pixpil-s-i-eastward-i-); [Red Bull](https://www.redbull.com/my-en/eastward-interview)

**Sea of Stars (Sabotage)**
- [DEV] Sabotage describes a custom-made render pipeline; lighting is tied to a day/night cycle the player can shift. (snippet) — [PlayStation Blog](https://blog.playstation.com/?p=366730)
- [DEV] One engineer worked on the dynamic lighting from 2018, and per Thierry Boulanger "all of the assets that we make have to answer to the technical needs of the dynamic lighting". (snippet) — [MobileSyrup, 11 Sep 2023](https://mobilesyrup.com/2023/09/11/sea-of-stars-level-design-sabotage-studio-thierry-boulanger-interview/)

**Dead Cells (Motion Twin)**
- [DEV] Three art pillars: saturated palette, Celtic architecture, alchemy; summed up as "Always saturated, but never welcoming." The team deliberately did not copy the desaturated high-contrast look of Salt and Sanctuary or the Souls games. (opened) — [Game Developer, Art Design Deep Dive, 3 Apr 2018](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] The "retro-modern" feel combines pixel art and square level design with heavy saturation, particles, normal maps and 3D lighting; normal maps are hand-drawn in Photoshop because plug-in output was too flat, blurry or embossed. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)

**Children of Morta (Dead Mage)**
- [DEV] "The world of Morta is not exactly in pixels resolution... The puppets are pixelated but we shine them with real lights"; the studio combines frame-by-frame animation, hand-painted art and modern lighting. (snippet) — [TechRaptor](https://techraptor.net/content/how-dead-mage-created-the-art-for-children-of-morta)

**Katana ZERO (Askiisoft)**
- [DEV] Justin Stander: "I used this big neon lighting effect, and that pretty much covered every single blemish that there could have been, because there are a lot of mismatched assets and styles in the game." (snippet) — [MCV](https://www.mcvuk.com/business-news/askiisoft-katana-zero/)
- [CRITIC] Red Bull describes the surface as 1980s neon and blurry VHS video artefacts. (snippet) — [Red Bull](https://redbull.com/us-en/katana-zero-developer-justin-stander-interview)

**Octopath Traveler / HD-2D (Square Enix, Acquire)**
- [Secondary] HD-2D combines 2D pixel characters with 3D environments and makes extensive use of modern rendering effects including dynamic lighting and depth of field. (snippet) — [Wikipedia: HD-2D](https://en.wikipedia.org/wiki/HD-2D)
- [DEV] For Octopath Traveler II, Acquire pointed to dynamic day and night lighting as the visible upgrade, and aimed for high-resolution artwork that "just barely looked like it could belong in a pixel-art game". (snippet) — [Unreal Engine interview](https://www.unrealengine.com/developer-interviews/octopath-traveler-ii-builds-a-bigger-bolder-world-in-its-stunning-hd-2d-style)

**Signalis (rose-engine)**
- [DEV/interview] Art is described as graphic, minimalist, technical, anime-inspired retrotech pixel art coming from the artist's personal style, with 3D objects held to the same level of detail as sprites. (snippet) — [IndieGraze interview](https://indiegraze.com/?p=989)
- [CRITIC] Reviews credit a CRT-style filter and low-poly PS1-era models; one preview notes the dim lighting can make some locations hard to read. (snippet) — [OpenCritic review listing](https://opencritic.com/sunrise-parabellum/review/13889/signalis); [COGconnected](https://cogconnected.com/preview/signalis-preview-2/)

**Loop Hero (Four Quarters)**
- [CRITIC/PLAYER] Reviewers credit the limited palette and optional CRT filter with setting it apart from other pixel indies; PC Gamer calls it one of the best "non-specific CRT era"-style games. (snippet) — [Backloggd review](https://www.backloggd.com/u/conman/review/980897); [PC Gamer](https://pcgamer.com/best-design-2021-loop-hero)

**Noita (Nolla Games)**
- [PLAYER, unverified] A forum commenter says Noita's lighting is done at HD precision rather than at the low-res simulation resolution. (snippet) — [r/howdidtheycodeit mirror](https://lr.eu.psf.lt/r/howdidtheycodeit/comments/1jbb5ij/does_noita_put_the_entire_environment_display)

### Inferences
- Across Animal Well, Eastward, Dead Cells, Sea of Stars and Children of Morta, the distinctive look is the product of an asset contract, not a post effect: every asset carries extra hand-authored data (normal or bump maps, layer assignment) so that the lighting system has something to work with. Boulanger's remark that all assets "have to answer to" the lighting is the clearest statement of the cost.
- Animal Well's colour thresholding of the fluid layer and Octopath II's "just barely" pixel art describe the same guardrail from two sides: effects are quantised or restrained so they do not break the pixel-art read.
- Stander's Katana ZERO quote suggests a practical side benefit: a strong unifying light or colour treatment hides inconsistency between assets, which matters for small teams with mixed-source art.
- Hyper Light Drifter shares the 480x270 canvas with many low-res games; its developer's stated differentiators are colour, contrast, silhouette and mood, not lighting technology. So a distinctive look at that resolution has been achieved without dynamic lighting.

### Gaps
- Not sourced within budget (no findings, do not assume): World of Horror, Cocoon, Rain World, Dome Keeper, Blasphemous (only a forum opinion that it avoids saturated colour), Kingdom, Moonlighter, Unsighted, Minishoot' Adventures, Nova Drift.
- Hyper Light Drifter: no developer statement found on flat colour fields or gradients specifically.
- Noita: the GDC talk "Exploring the Tech and Design of Noita" exists but its lighting content was not retrieved; glow and fog-of-war details are unverified.
- Obra Dinn: Pope's TIGSource devlog (the primary source) was not opened; details above are from secondary summaries.
- Signalis: nothing found in the developers' own words about the red accent or palette decisions.
- Loop Hero: the claim that the lead artist insisted on the CRT filter came only from a fan-wiki-style page and is unverified; excluded from findings.

## 3. Restricted-palette and palette-led identities: is there a "the palette is the light" direction?

### Takeaway
Pixel-art craft writing is explicit that ramps should shift hue as they shift brightness, and at least one open-source technique (LutLight2D) makes light literally an index into hand-authored per-colour ramps instead of a multiply-to-black. I found no shipped commercial game whose developers state "the palette is the light" as their direction, so that framing appears to be open territory rather than an established convention.

### Cited Findings
- [GUIDE] Raymond Schlitter (Slynyrd): "A good color ramp should also apply hue-shifting, which is a transition in hue across the color ramp." "Many beginners overlook hue-shifting and end up with 'straight ramps' that only transition brightness and saturation," and such colours "will lack interest and be difficult to harmonize with ramps of a different hue." (opened) — [Pixelblog 1: Color Palettes](https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes)
- [GUIDE] Slynyrd's worked numbers: "9 swatches per ramp with 20 degrees of positive hue shift between each swatch"; "20 is about as high as I go"; "positive hue shift usually results in more natural colors, warming as they become brighter"; "Saturation peaks around the middle and never fully goes to 100, or 0"; "As the colors reach high brightness levels it's important to decrease saturation, or you'll end up with intense eye burning colors." (opened) — [Pixelblog 1](https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes)
- [GUIDE] Slynyrd: "Because of the hue shift every color is surrounded by colors that can work together"; his Mondo palette has 128 colours, but "A little color goes a long way with pixel art". (opened) — [Pixelblog 1](https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes)
- [GUIDE, community] The warm-light/cool-shadow rationale as commonly stated: shadows lean blue as if lit by sky, highlights lean yellow as if lit by sun. (snippet) — [OpenGameArt forum, "Some insights about pixel art color ramps"](https://lpc.opengameart.org/node/20643)
- [DEV, tool author] LutLight2D: "The general idea is to make each color have its own shading gradient defined manually." Ramps are stored in a PNG that "contains shading gradient for each color from the palette, starting from the original, lightest, to the darkest"; "The color for replacement is taken from the tables depending on the brightness from the lighting texture." (opened) — [NullTale/LutLight2D](https://github.com/NullTale/LutLight2D)
- [DEV, tool author] LutLight2D claims it "keeps the original colors of the palette and can create unusual stylization effects", including materials "only visible in shadow or light" (e.g. eyes that stay visible in shadow, outlines that appear only in shadow), and calls the usual linear white-to-black multiply "not very good". Interpolation between ramp steps is optional. (opened) — [NullTale/LutLight2D](https://github.com/NullTale/LutLight2D)
- [DEV] Dead Cells draws parallax textures in greyscale and applies a gradient map to set the biome palette; "changing the map changes the whole biome's feel" (paraphrase of the article). (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Animal Well thresholds simulated fluid colours "to fit in with the rest of the pixel art" (an example of forcing a continuous effect back onto the art's colour set). (opened) — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- [DEV, small project] A Rhythm Quest devlog describes a palette shader that maps input pixel brightness to a set of output colours so source art can be greyscale. (snippet) — [Rhythm Quest Devlog 15](https://rhythmquestgame.com/devlog/15.html)
- [GUIDE] A shader tutorial notes that with an indexed palette texture neighbouring values can point to completely different colours rather than interpolating. (snippet) — [Cyanilux: Swapping Colours](https://www.cyanilux.com/tutorials/color-swap/)

### Inferences
- The craft rule (hue-shifted ramps, warm lights, desaturated extremes) is about how an artist paints a static sprite. LutLight2D and Dead Cells' gradient maps show the same rule can be applied at runtime: light intensity or greyscale value selects a position on an authored ramp. Combining these is a coherent, sourced basis for a "palette is the light" direction, even though no game was found claiming it.
- Because ramps are per colour, this approach gives art-directable outcomes that a multiply cannot: a colour can be defined to stay bright in shadow (LutLight2D's eyes example). That is directly useful for readability: reserved gameplay colours can be given ramps that do not darken.
- Slynyrd's warning about high-brightness, high-saturation colours being "eye burning" is a constraint on the bright end of any light ramp, and interacts with photosensitivity guidance in section 7.

### Gaps
- No commercial game found whose developers describe lighting as movement along palette ramps. Absence in ~40 queries is not proof of absence.
- Lospec, Pixel Joint, Pedro Medeiros (Saint11) and AdamCYounis material was not retrieved; only Slynyrd was opened.
- No source found on how ramp-indexed lighting behaves with coloured lights (multiple hues of light on one ramp).

## 4. Per-room or per-biome mood: how do games make areas feel different with the same art?

### Takeaway
The clearest documented method is Dead Cells': greyscale art plus a per-biome gradient map and a handful of tunable atmosphere variables, governed by a palette-scheme rule (complementary indoors, analogous outdoors). Eastward and Sea of Stars use time of day, fog and light shafts for the same purpose.

### Cited Findings
- [DEV] Dead Cells: interior levels use complementary palettes for a confined feeling; outdoor levels use analogous palettes for depth. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Dead Cells: Promenade of the Condemned was first orange and fire-like; after level order changed the team switched it to a blue version with a new gradient map, i.e. a whole biome was re-mooded without redrawing. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Dead Cells: other per-biome variables tuned in an in-house tool include lighting and shader colour, smoke, water, mist and vegetation density. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Dead Cells: warm/cold is used narratively, e.g. the protagonist rises in warm light while a giant's cadaver lies in cold-coloured shadow. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Eastward: lighting conveys weather and time of day, with fog layers and sunbeams at dawn and dusk. (opened) — [Game Developer](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures)
- [CRITIC] Sea of Stars: sprites and environments react as light moves from east to west through the day. (snippet) — [Astrolabe](https://astrolabe.aidanmoher.com/astrolabe-feature-sea-of-stars-is/)
- [CRITIC] Signalis: each location has its own mood through lighting and palette. (snippet) — [Medium review](https://medium.com/new-game-plus/signalis-review-a-hidden-horror-gem-cb2566bfebee)

### Inferences
- Dead Cells' gradient-map workflow is the cheapest sourced way to get many moods from one art set, and it is compatible with procedural generation (the article describes it in a procedurally decorated game).
- A simple, statable rule per area type (complementary vs analogous) appears to be how a team keeps many biomes coherent; it is a rule about palette relationships, not about specific colours.

### Gaps
- No source found on per-room (as opposed to per-biome) ambient changes in a roguelike, e.g. shop rooms, boss rooms or treasure rooms having their own ambient colour.
- No source found on firelight or torch-lit rooms specifically in a top-down shooter.
- Hades' per-biome colour scripting was not sourced.

## 5. Light as game feel and feedback: what do designers say works?

### Takeaway
Sourcing here is thin. The canonical reference (Jan Willem Nijman's "The Art of Screenshake") was only reachable through a summary that names two of its thirty tweaks; I found no designer statement specifically about muzzle flashes or explosions lighting a room, glowing pickups, or low-health colour states.

### Cited Findings
- [DEV] Nijman's talk demonstrated "30 minor tweaks"; the two reported are "making the screen shake slightly in the opposite direction of the player's gunfire" and "adding a 33% chance of enemies exploding harmlessly on death". (opened) — [Game Developer, 2 Jan 2014](https://gamedeveloper.com/design/vlambeer-co-founder-shares-advice-on-building-better-action-games)
- [DEV, via secondary] In a Rock Paper Shotgun interview as relayed by a blog, Nuclear Throne's shot feedback includes the camera being kicked back 6 pixels from the aim point and screenshake increased by 4, decaying quickly. (snippet) — [Infovore: Making Game "Feel"](https://infovore.org/?p=5275)
- [GUIDE] Boghog's shmup guide: "Explosion sprites should be large, significantly bigger than the enemy sprite"; "giving players thick, fast, noticeable bullet streams can not only enhance your game's feel, but also the visibility." (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] The same guide warns that feedback effects compete with threats: yellow and orange bullets "tend to overlap with explosions & golden items", and enemy bullets "should always be drawn on top of ... explosions." (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [DEV] Dead Cells' artists say saturated colours help keep the player "awake and alert" and speed up reactions (their claim, no study cited). (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [CRITIC] Hades reviewers describe maximal boon builds as "like looking at a fireworks display going off", with effects able to hide a telegraph; one review asks for readability toggles such as a subtle enemy outline. (snippet) — [Wolf's Gaming Blog](https://wolfsgamingblog.com/2020/10/25/hades-review-supergiant-outdid-themselves/); [Final Boss, Hades II review](https://finalboss.io/hades-ii-review-after-70-hours-did-supergiant)

### Inferences
- The sourced guidance treats feedback effects and threat readability as competing for the same visual budget. Light-emitting feedback (muzzle flash lighting the room, explosions) raises local brightness exactly where bullets need contrast, so the shmup rule "bullets above explosions" would need a lighting equivalent (bullets unaffected by, and drawn after, feedback light).
- Player-originated light (thick bright shot streams) doubles as a position cue for the player's own character, per Boghog. A light the player character carries or emits could serve the same locating function.

### Gaps
- The full list of "Art of Screenshake" techniques (commonly cited as including muzzle flash, impact effects and hit pause) was not retrieved from a citable page; I am not listing them from memory.
- No designer source found on: explosions or muzzle flashes casting dynamic light as feel, pickup glows, power-up auras, low-health vignettes or danger colour states.
- No Hades art-direction talk was located; the only developer readability statement found is Greg Kasavin's that Hades was meant to be very readable for someone watching beside you or on a stream. (snippet) — [Game Developer](https://www.gamedeveloper.com/design/supergiant-s-fourth-outing-i-hades-i-introduces-a-more-mature-organized-dev-process)

## 6. Readability: how do bullet-hell and action games keep projectiles, enemies and the player readable?

### Takeaway
The explicit guidance converges on value, not hue: keep backgrounds in low-contrast midtones so extreme lights and darks are free for gameplay objects, build bullets from a bright core beside a dark edge, reserve hues that the environment and effects do not use, and draw enemy bullets above everything. Dead Cells adds a ranked contrast hierarchy with threats at the top.

### Cited Findings
- [GUIDE] "danmaku games must have exceptionally good visibility to guarantee a fair, non-frustrating player experience." (opened) — [Boghog's bullet hell shmup 101](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] Bullets "put light & dark values side-by-side": very bright glowing cores next to dark elements, so they read on any background. (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] "Low contrast backgrounds that rely primarily on midtones also help with visibility" because they "let you freely use extreme values for important elements." (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] Reds, pinks and purples are common bullet colours because "they are less likely to clash with commonly used colours"; yellow and orange risk clashing with explosions and golden items. (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] "Enemy bullets should always be drawn on top of other game objects such as player sprites, projectiles, items and explosions"; smaller, faster bullets above larger, slower ones. (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] "Chunking patterns is vital for visibility"; "single stray bullets are hard to read and can often feel unfair"; hard-to-predict bullets may need trails; "Animation also helps bullets stand out." (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [GUIDE] "players won't have the time to look at their ships"; they infer position from the shot stream, silhouette and nearby cues; the hitbox should be perfectly centred for consistency. (opened) — [shmups.wiki](https://shmups.wiki/library/Boghog's_bullet_hell_shmup_101)
- [DEV] Dead Cells' readability priority order: (1) collisions and paths must contrast strongly with the background; (2) interactables get mid-level contrast; (3) threats get the highest saturation, contrast and brightness. Gameplay components keep a consistent visual structure across biomes, and background layer opacity is adjusted for legibility. (opened) — [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- [DEV] Hyper Light Drifter: readability at low resolution was "the most important thing", with colour and silhouette as the main tools (machine-translated). (opened) — [Automaton](https://automaton-media.com/articles/interviewsjp/20170525-47328/)
- [GUIDE, dated 2015] A shmup rules article: make sure bullets are visible at all times, using bright colours and high contrast. (snippet) — [Game Developer: Designing smart, meaningful SHMUPs](https://gamedeveloper.com/design/designing-smart-meaningful-shmups)
- [CRITIC analysis] Cuphead keeps backgrounds less saturated and less dense so interactive elements stand out. (snippet; page returned 403 when opened, so the attribution between author analysis and developer statement is unconfirmed) — [SUPERJUMP: Creating Clarity in Cuphead](https://medium.com/super-jump/creating-clarity-in-cuphead-b938eabb89f3)
- [PLAYER] Shmup players' most common complaint is bullets whose colour or shape matches the background; hue preferences conflict (some find blue hard to see); one thread notes visibility differs between displays. (snippet) — [shmups.system11.org: Preferred Bullet Colour?](https://shmups.system11.org/viewtopic.php?p=1409882)
- [PLAYER/CRITIC] Requests for effect-opacity or visibility sliders recur across action games; Soulstone Survivors ships one. (snippet) — [Steam, Soulstone Survivors](https://steamcommunity.com/app/2066020/discussions/0/3591086730691827584)

### Inferences
- Boghog's midtone-background rule and a strong dynamic-lighting look are in direct tension: lighting pushes the environment into the extreme values the guide reserves for gameplay objects. The sourced ways to reconcile this are (a) keep the lit environment's value range compressed (a floor on darkness and a ceiling on brightness), (b) bullets that carry their own light/dark pair so they do not depend on the background, and (c) draw order with bullets on top and outside the lighting pass.
- Dead Cells shows a saturated, normal-mapped, 3D-lit pixel game can stay readable if the hierarchy is explicit and threats own the top of saturation, contrast and brightness. The implication for a lit shooter is that environment lights should never be the brightest or most saturated thing on screen.
- The "reds, pinks, purples" convention and the Gungeon "pink and blue rounds" description point the same way: bullet hues are chosen by exclusion from the environment and effects palette. In a palette-led game this is a palette-design decision made up front (reserve hues or ramps for threats).
- "Unlit bullet layer" as a named practice was not found in any source; it is the researcher's synthesis of the draw-order and bright-core rules.

### Gaps
- No Hades art-direction talk or Supergiant statement on enemy/attack colour coding was found; the Hades material is reviewers only.
- Cuphead clarity article could not be opened (403).
- No numeric guidance found (contrast ratios or luminance deltas between bullets and background).
- No source found on outlines as a readability device in lit pixel art, or on colour-blind-safe bullet palettes specifically.

## 7. Risks: darkness mechanics in fast action games, and flashing-light guidance

### Takeaway
Player reaction to darkness that hides threats in a fast roguelike is clearly negative in the one well-documented case (The Binding of Isaac's Curse of Darkness), and players defeat it with gamma settings. Photosensitivity guidance is consistent across WCAG, Xbox and Game Accessibility Guidelines: no more than three flashes per second over roughly 20-25% of the screen, with saturated red held to a stricter standard, and removal preferred over warnings.

### Cited Findings

**Darkness reception**
- [PLAYER] Binding of Isaac players on Curse of Darkness: "Playing Dank Depths and running into enemies you can't even see isn't as fun as it sounds"; another complains of eye strain; a mod description says Repentance went "overkill" making it darker. A minority says it "isn't a big deal". (snippet) — [Steam discussion](https://steamcommunity.com/app/250900/discussions/0/5673948479046090103); [Steam Workshop comments](https://steamcommunity.com/sharedfiles/filedetails/comments/2450173733)
- [PLAYER] Players report turning gamma up to circumvent the darkness; the wiki notes an item (Night Light) reduces the low-visibility drawback. (snippet) — [Steam discussion](https://steamcommunity.com/app/250900/discussions/0/3068614788761797628/?ctp=169); [Isaac wiki: Curse of Darkness](https://bindingofisaacrebirth.wiki.gg/wiki/Curse of Darkness)
- [CRITIC] Signalis (slow-paced horror) still drew a note that lighting makes some locations hard to read. (snippet) — [COGconnected](https://cogconnected.com/preview/signalis-preview-2/)

**Photosensitivity guidance**
- [GUIDE] WCAG 2.3.1 (Level A): content must not contain "anything that flashes more than three times in any one second period, or the flash is below the general flash and red flash thresholds." (opened) — [W3C Understanding SC 2.3.1](https://www.w3.org/WAI/WCAG21/Understanding/three-flashes-or-below-threshold.html)
- [GUIDE] WCAG definitions: a general flash is "a pair of opposing changes in relative luminance of 10% or more of the maximum relative luminance (1.0) where the relative luminance of the darker image is below 0.80"; a red flash is "any pair of opposing transitions involving a saturated red"; "A flash consists of two opposing transitions." (opened) — [W3C](https://www.w3.org/WAI/WCAG21/Understanding/three-flashes-or-below-threshold.html)
- [GUIDE] WCAG area test: content passes if concurrent flashing occupies no more than 25% of any 10-degree visual field, approximated as a 341 x 256 pixel rectangle on a 1024 x 768 display; fine balanced patterns such as white noise or checkerboards with squares under 0.1 degree are excepted; "no tool is necessary ... if flashing is less than or equal to 3 flashes in any one second." (opened) — [W3C](https://www.w3.org/WAI/WCAG21/Understanding/three-flashes-or-below-threshold.html)
- [GUIDE] Xbox Accessibility Guideline 118: about 1 in 4,000 people can have a seizure from such imagery, many without prior diagnosis, "This is why eliminating game content that can potentially cause photosensitive seizures is preferred over splash-screen warnings or other methods." "All games should be tested for photosensitive seizure triggers, regardless of whether the game includes intentional flashing." (opened; page dated 13 Nov 2026) — [Microsoft Learn, XAG 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118)
- [GUIDE] XAG 118 failure criteria: flashes more than approximately three per second, covering approximately 20% or more of the screen; "Lower intensity flashing can also cause a failure if it's continued for an extended period of time." Red flash applies when either extreme is saturated red (R/(R+G+B) >= 0.8). Remedies: reduce contrast between brightest and darkest parts, reduce frequency, reduce size, desaturate red. (opened) — [XAG 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118)
- [GUIDE] XAG 118 spatial patterns: alternating high-contrast bands with more than 10% contrast difference over approximately 20% of the screen fail. Repetitive flashing also affects autistic players, migraine sufferers and people with sensory processing disorder. (opened) — [XAG 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118)
- [GUIDE] Game Accessibility Guidelines triggers: any flashing sequence longer than 5 seconds; more than 3 flashes per second over 25% or more of the screen; moving repeated patterns over 25%, static repeated patterns over 40%; more than 8 static or 5 moving high-contrast stripes. A flash includes "any change to or from red" and fast cuts. (opened) — [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/avoid-flickering-images-and-repetitive-patterns/)
- [GUIDE] GAG: if triggers cannot be removed, give clear warnings and consider an option to disable; "the term 'epilepsy safe' must never be used" and settings should be named for what they do, e.g. "screen flash effects" or "effects intensity". Best-practice examples: Even the Ocean, TowerFall. Testing: the Harding test. (opened) — [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/avoid-flickering-images-and-repetitive-patterns/)
- [GUIDE] Thresholds conflict slightly between sources: Xbox says approximately 20% of the screen; GAG and WCAG say 25% (WCAG of a 10-degree field, not of the whole screen). — [XAG 118](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118); [GAG](https://gameaccessibilityguidelines.com/avoid-flickering-images-and-repetitive-patterns/); [W3C](https://www.w3.org/WAI/WCAG21/Understanding/three-flashes-or-below-threshold.html)

### Inferences
- A lighting system makes flashes bigger. A muzzle flash that is a small sprite is far under the area threshold; the same flash casting light across a 480x270 room can exceed 20-25% of the screen. With automatic weapons firing more than three shots a second, room-filling muzzle light would meet both the frequency and the area criteria. Mitigations that follow directly from XAG 118's remedies: cap the radius and intensity of rapid lights, smooth them over time instead of toggling, and keep the darker state bright (the luminance definition only counts flashes where the darker image is below 0.80 relative luminance, and requires a 10% swing).
- Full-screen hit flashes and red low-health pulses fall under the stricter red-flash rule; desaturating red or keeping pulses slow is the documented fix.
- The Isaac evidence suggests darkness that removes threat information is read as unfair in this genre, and that players will override it with display settings anyway, so it also fails as a design constraint. Darkness as mood (a darker ambient with threats still fully visible) is not contradicted by anything found.
- CRT/scanline overlays are alternating high-contrast bands; XAG's spatial-pattern criterion (over 10% contrast, about 20% of screen) is the relevant check for any such filter. This is my reading of the guideline, not a statement in it.

### Gaps
- Only one game's darkness mechanic (Isaac) was sourced, and only from forum posts; no developer postmortem on a darkness mechanic in an action roguelike was found. Nothing found for Enter the Gungeon, Hades II or Dead Cells.
- No source found that tests whether dynamic light from gunfire in a shipped game passes the Harding test.
- No game-specific guidance found on bloom or HDR brightness and photosensitivity.
