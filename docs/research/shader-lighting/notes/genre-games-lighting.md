# Lighting and shaders in shipped 2D pixel-art action games (genre survey)

Reading notes for the report writer:

- Confidence tags: **[P-high]** = primary source (developer-written or developer-quoted), page text read in full by me. **[P-snippet]** = primary source, but I only saw a search-engine excerpt because the page would not load; wording may be inexact. **[Mod-doc]** = modding documentation written by someone with access to the game's code/behaviour, not the original developer. **[Secondary]** = press narration, forum users, reviews. **[Unsourced-secondary]** = an article that cites nothing; treat as unverified.
- Coverage is very uneven. Good primary material was found for Celeste, Graveyard Keeper, Dead Cells, Animal Well, Nuclear Throne (via mod docs), Moonlighter and (partly) Eastward. For Enter the Gungeon, Blazing Beaks, Hyper Light Drifter, Wizard of Legend, Archvale, Tiny Rogues, Katana ZERO and Noita I found **no usable source on the rendering technique**; those are listed under Gaps and nothing about them below is filled in from memory.
- One off-list game (Bloodless) is included because it is the only shipped palette-restricted lighting example a primary source turned up.

## 1. Per game: is there dynamic lighting, and which technique?

### Takeaway
Among the games with primary sources, three distinct families appear: (a) a darkness surface with holes punched in it (Nuclear Throne) or per-light masks with shadow cut-outs (Celeste); (b) hand-authored normal maps under real engine lights, often with a LUT or gradient map on top (Dead Cells, Graveyard Keeper, Animal Well, Eastward); (c) no dynamic lighting at all, with light painted as overlaid sprites (Moonlighter). No primary source was found for any of the twin-stick roguelikes at the top of the priority list other than Nuclear Throne.

### Cited Findings

**Nuclear Throne (GameMaker) — darkness overlay with punched holes, subtractive blend**
- Lighting only exists on "dark levels". The system "clears a surface with white color, then 'punches out' black and gray holes in the surface, then draws it with subtractive blending mode over the game, having it that white areas of surface become black on screen, gray areas darken the image, and black areas leave the image unaffected." [Mod-doc, high confidence; written by the author of Nuclear Throne Together, who works against the game's code] — [NTT GML scripting docs](https://yal.cc/r/17/ntt/gml/)
- Two-tier light per source: the game first draws gray circles (dim outer range), then black circles (fully lit inner range). Mod hooks mirror that order: `draw_dark_begin` (after the surface is cleared), `draw_dark` (after the game's gray circles), `draw_dark_end` (after the game's black circles). [Mod-doc, high] — [NTT GML scripting docs](https://yal.cc/r/17/ntt/gml/)
- The doc's example uses a gray circle of radius `30 + random(4)` and a black circle of radius `20 + random(4)`, i.e. hard-edged, two-step, per-frame jittered circles rather than a smooth gradient. This is example mod code, not the game's own values. [Mod-doc, high for the mechanism; the radii are illustrative only] — [NTT GML scripting docs](https://yal.cc/r/17/ntt/gml/)
- Darkness is a per-level switch: the example forces it with `with (TopCont) darkness = 1`. The surface can be re-cleared to a non-white colour (example `draw_clear(dddddd)`) so that "completely dark areas [are] still visible". [Mod-doc, high] — [NTT GML scripting docs](https://yal.cc/r/17/ntt/gml/)
- Bloom is a separate draw pass with its own hook: `draw_bloom` "Can be used to draw custom bloom, such as on projectiles." Shadows are another pass: anything drawn in `draw_shadows` "will be displayed in black semi-transparent color like shadows are." [Mod-doc, high] — [NTT GML scripting docs](https://yal.cc/r/17/ntt/gml/)
- A search excerpt of the older NTT wiki adds that `draw_dark_begin` runs "on dark levels where TopCont.darkness equals 1, before any lights are drawn", and suggests drawing dimmer ranges by lowering alpha to 0.5. [Mod-doc, snippet only; the page itself returned 404] — [NTT wiki mod.gml page](https://bitbucket.org/YellowAfterlife/nuclearthronetogether/wiki/Scripting/Mods/mod.gml)

**Celeste (XNA/MonoGame, 320x180) — per-light masks with shadow cut-outs, packed into one atlas**
- Requirement: "the lights needed to actually hit walls", so plain spotlights were insufficient. [P-high] — [Noel Berry, "Remaking Celeste's Lighting"](https://noelberry.ca/posts/celeste_lighting)
- First implementation built a visibility mesh per light by raycasting to wall edges; it was abandoned for edge cases, floating-point bugs and CPU cost. [P-high] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)
- Shipped approach ("cutout"): draw the light's spotlight gradient into a mask texture, then for each nearby wall surface draw a single shadow-projection quad that erases the light behind it. [P-high] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)
- Each light's mask occupies a single colour channel (R, G, B or A), so one texture region holds four lights. Lights are packed into a grid on one large texture: 2048x2048 with at most 256x256 per light gives 64 cells x 4 channels = up to 256 lights, rendered with one mask pass and one pass to screen. [P-high] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)
- At draw time a shader outputs the light's colour multiplied by the mask in its channel. The article does not state the final blend mode onto the scene or any blur step. [P-high for what is said; the omission is real] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)
- No normal maps, LUTs or bloom are mentioned in this article. [P-high as an absence in this source only] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)

**Graveyard Keeper (Unity) — normal-mapped sprites under Unity lights, plus LUT grading**
- "The game uses the default Unity lights"; every sprite has its own normal map. Artists paint the sprite lit from four sides with a brush and a script merges those into a normal map (the author points to Sprite Lamp for the same idea). [P-high] — [Svyatoslav Cherkasov, Game Developer](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Fake depth: a shader compares the vertical position of the light and the sprite; if the sprite is in front of the light, the light fades out quickly rather than cutting off. [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Time-of-day ambient is driven by a gradient (darker and bluer at night); on top of that a LUT is applied, and the artist authored 10 LUTs (night, twilight, evening, etc.). [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Shadows are not computed: each object has up to 4 shadow sprites (1 sun + 3 nearest dynamic lights), picked from about ten reusable shapes and rotated in the vertex shader. [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)

**Dead Cells (Heaps/Haxe) — hand-painted normal maps + dynamic 3D lights + gradient-mapped backgrounds**
- "The backgrounds and decorations are done in PA and then redrawn in normal maps. This allows us to use our dynamic 3D lighting system to create different tints and reliefs on our items." Example given: "a torch on the left of a statue will light up the statue from the correct direction while respecting its base colours." [P-high; Motion Twin, answers attributed to Steve Filby] — [80.lv interview](https://80.lv/articles/interview-with-the-developers-of-dead-cells)
- Normal maps are painted by hand in Photoshop rather than generated by plug-ins. [P-high] — [Motion Twin art deep dive, Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Background parallax textures are drawn in grayscale and coloured by a gradient map: "Modifying the gradient map is then all we need to do in order to change the color palette of a biome." [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Characters are 3D models (3DS Max) rendered to low-res sprites by an in-house tool. [P-high] — [80.lv interview](https://80.lv/articles/interview-with-the-developers-of-dead-cells)
- Neither article describes bloom, a toon shader, or a LUT. [P-high as an absence in these two sources] — [80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells); [Game Developer](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)

**Animal Well (custom C++ engine) — many composited layers, hand-drawn normal maps, rim-light look**
- "Animal Well is rendered in many different layers that all get composited together in fairly complicated ways." Background scenery responds to light direction via normal maps: "I manually draw the normal maps, right alongside the rest of the game's art." [P-high; Billy Basso] — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- Far backgrounds are raymarched signed-distance-field shapes with raymarched reflections, lit by light sources defined in the layers in front of them. [P-high] — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- A dedicated layer runs a Navier-Stokes fluid simulation for smoke and water; sprites are injected as dye, and "Special care is also taken to threshold the colors to fit in with the rest of the pixel art." [P-high] — [PlayStation Blog](https://blog.playstation.com/?p=367113)
- Basso on why he did not use ordinary point lights: "they have point lights and stuff, they have a smooth gradient, and that clashes with pixel art." With his rim-light shader, "Everything was now kind of in shadow, but the edges were highlighted". [P-high for the quotes; the article says the rim-light shader was added late thanks to engine control] — [Game Developer](https://gamedeveloper.com/design/why-animal-well-s-home-brewed-engine-was-key-to-its-success)
- The PlayStation Blog post does not mention bloom, colour grading, or CRT filtering. [P-high as an absence in this source] — [PlayStation Blog](https://blog.playstation.com/?p=367113)

**Eastward (custom MOAI-based engine) — deferred shading over hand-painted bump/normal data**
- "Eastward is a 3D game with a 2D perspective!"; assets are rebuilt in a 3D environment, "ready to be hand painted in the bump map one by one to ensure they have the correct lighting performance in-game." Also mentions fog layers and sunbeams at dawn/dusk. [P-high; Tommo Zhou, lead programmer] — [Game Developer](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures)
- "The lighting is basically general deferred shading, which enables our designer to put more lights into the level" and adjust ambient tones for mood. [P-snippet; the Red Bull page loaded empty for me. A second search result attributed the same quote to the Game Developer article above, but that article's text as I read it did not contain it — attribution between the two is unresolved] — [Red Bull interview](https://www.redbull.com/my-en/eastward-interview)
- A Pixpil Tumblr post on the technique reportedly exists and was recreated by a third-party developer; I could not load either the Reddit thread or the Tumblr post. Commenters there disagree on whether it is normals only or normals plus depth. [Secondary, low] — [Reddit thread mirror](https://axebps-redlib.hf.space/r/computergraphics/comments/1iwo1u4/deferred_lighting_pixelart)

**Moonlighter (Unity) — no dynamic lighting**
- "There is no dynamic lighting." Light is faked with "the superposition of sprites to give the impression of light" (example: Rynoka at night). The game does use custom shaders, mesh deformations and camera post-processing. [P-high for the quotes; the interviewee is Javier Giménez — the page summary I got labelled him as 11 bit studios (the publisher), which should be checked, as the developer is Digital Sun] — [80.lv](https://80.lv/articles/moonlighter-building-pixel-art-preparing-for-switch/)

**Children of Morta (Unity) — custom pipeline, technique not disclosed**
- The postmortem credits "a customized rendering pipeline that helped us integrate some unique lighting techniques" with a standard 2D pixel-art pipeline, plus "advanced lighting techniques, post-process effects". No mechanism is given. [P-high; Amir H. Fassihi] — [Game Developer postmortem](https://gamedeveloper.com/design/postmortem-children-of-morta)
- The pixel art is scaled up about 4x to full HD so that lighting can be computed at screen resolution rather than art resolution. [P-snippet; page returned 403] — [TechRaptor interview](https://techraptor.net/content/how-dead-mage-created-the-art-for-children-of-morta)

**Sea of Stars (Unity) — custom render pipeline, internals not found**
- Dynamic lighting was the founding idea, and the lighting programmer was one of the first two people on the game: "that's been a full-time job for him for five years straight." "The pipeline, all of the production, all of the assets that we make have to answer to the technical needs". [P-high; Thierry Boulanger] — [MobileSyrup interview](https://mobilesyrup.com/2023/09/11/sea-of-stars-level-design-sabotage-studio-thierry-boulanger-interview/)
- Described by the studio as a "custom-made render pipeline" enabling full dynamic lighting. [P-snippet] — [Sabotage press kit](https://sabotagestudio.com/presskits/sea-of-stars)

**Core Keeper (Unity) — only release-note level detail**
- The 2023 "Quality of Love" update added raymarched shadows and reworked indirect lighting so emissive surfaces emit light. [P-snippet; press release text did not load on fetch] — [Game Developer press release](https://www.gamedeveloper.com/press-release/core-keepers-quality-of-love-update-introduces-visual-improvements-musical-instruments-seasonal-valentines-content)
- A 2026 article claims a per-tile light grid; it cites no source at all and reads as generic advice. Do not rely on it. [Unsourced-secondary] — [foro3d](https://foro3d.com/en/2026/mayo/iluminacion-dinamica-en-pixel-art-el-caso-tecnico-de-core-keeper.html)

**Octopath Traveler (UE4, HD-2D) — brief**
- Acquire found ordinary combat effects lacking and added point lights alongside effects; point lights let sprites cast shadows into the 3D scene. [P-snippet; Unreal page returned 403] — [Unreal Engine spotlight](https://www.unrealengine.com/en-US/spotlights/octopath-traveler-s-hd-2d-art-style-and-story-make-for-a-jrpg-dream-come-true)

**Hyper Light Drifter (GameMaker) — nothing from the developer**
- Only forum users' descriptions exist in what I found: "It's soft lights on top of traditional colour limited pixel art", and the pulsating full-screen glow is "achieved with shaders". No poster is a Heart Machine developer. [Secondary, low] — [Steam discussion](https://steamcommunity.com/app/257850/discussions/0/357284767236620083)

### Inferences
- Nuclear Throne's two-tone hard circles are effectively a 3-level posterised light (dark / dim / lit) rather than a smooth falloff. That follows from the gray-then-black circle order in the mod docs; the docs do not use the word "posterised".
- Celeste's and Nuclear Throne's systems are both "mask" systems that never touch per-sprite data, which is why neither needs extra art per asset; the normal-map games all describe per-asset authoring.
- The Dead Cells split (dynamic lights on normal-mapped scenery, gradient maps for background colour) suggests lighting and palette control were treated as separate layers, but neither article states how the two compose.

### Gaps
- **Enter the Gungeon**: four searches (general, modding-guide, shader-property names, developer interview) returned nothing on lighting. The modding guide's shader section only covers writing custom sprite shaders (Jammed, Rainbow) and its index page had no content — [ETG modding guide](https://mtgmodders.gitbook.io/etg-modding-guide/shaders). Mod listings only confirm that the game has light culling and a room occlusion system as named subsystems — [Gungeon Go Vroom](https://thunderstore.io/c/enter-the-gungeon/p/CaptainPretzel/Gungeon_Go_Vroom). No render-pass or light-buffer description found. The decompiled-code route (modding Discord, dnSpy notes) was not reachable through web search.
- **Blazing Beaks**: only a GameMaker blog profile surfaced, with no rendering content in the excerpt — [GameMaker blog](https://gamemaker.io:443/en/blog/applava-blazing-beaks). Not fetched in full.
- **Hyper Light Drifter, Wizard of Legend, Archvale, Tiny Rogues, Katana ZERO**: no developer source on lighting found. For Katana ZERO the only related item is press narration that neon lighting helped blend mismatched assets — [MCV](https://www.mcvuk.com/business-news/askiisoft-katana-zero/) (snippet only).
- **Noita**: the GDC talk exists — [GDC Vault](https://gdcvault.com/play/1025695/Exploring-the-Tech-and-Design) — but its description covers simulation only and I could not read a transcript; no modding-wiki shader documentation surfaced.
- **Sea of Stars, Children of Morta, Core Keeper**: the developers confirm custom lighting but I found no description of buffers, normal/height data or blend modes.
- **Celeste**: final composite blend mode and whether the light buffer is blurred are not stated in the article.
- **Eastward**: the Pixpil Tumblr post was not retrieved; whether a depth/height channel is used is unconfirmed.

## 2. Do bullets, pickups, explosions and placed fires/torches light floors and walls, and how?

### Takeaway
Direct evidence is thin. The only confirmed projectile-related mechanism is Nuclear Throne's separate bloom pass (glow around the sprite, not light cast on the floor) and Octopath's point lights spawned with effects; torches as true lights are confirmed for Dead Cells and Graveyard Keeper.

### Cited Findings
- Nuclear Throne: projectiles get glow through the bloom pass (`draw_bloom`: "custom bloom, such as on projectiles"), which is independent of the darkness system. The darkness system is where lights are cut, by drawing circles at chosen positions. [Mod-doc, high] — [NTT GML docs](https://yal.cc/r/17/ntt/gml/)
- Dead Cells: placed torches are real lights acting on normal-mapped decor ("a torch on the left of a statue will light up the statue from the correct direction"). [P-high] — [80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells)
- Graveyard Keeper: torches, ovens and lamps are dynamic lights (default Unity lights) and each object also gets shadow sprites from its three nearest lights. [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Octopath Traveler: point lights are added alongside combat effects. [P-snippet] — [Unreal Engine spotlight](https://www.unrealengine.com/en-US/spotlights/octopath-traveler-s-hd-2d-art-style-and-story-make-for-a-jrpg-dream-come-true)
- Sea of Stars: a reviewer notes that magic abilities light up the nearby environment and objects cast shadows as lights move. [Secondary, medium; search excerpt, original review not identified individually] — [Sabotage press kit (context)](https://sabotagestudio.com/presskits/sea-of-stars)
- Core Keeper: after the 2023 update emissive surfaces emit light through the indirect lighting system. [P-snippet] — [press release](https://www.gamedeveloper.com/press-release/core-keepers-quality-of-love-update-introduces-visual-improvements-musical-instruments-seasonal-valentines-content)
- Celeste: the system supports up to 256 simultaneous lights cheaply, so many small emitters are feasible; the article does not list which objects carry lights. [P-high] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)

### Inferences
- In Nuclear Throne, whether each bullet also cuts a hole in the darkness surface on dark levels is not stated by the docs; the hook design (mods draw their own circles for their own objects) implies the base game does this per object type, but which types is unknown.

### Gaps
- No source found stating whether bullets cast light onto floors/walls in Enter the Gungeon, Blazing Beaks, Wizard of Legend, Archvale, Tiny Rogues or Hyper Light Drifter.
- No source found on explosion light flashes for any listed game.

## 3. How are moods per room, floor or biome handled?

### Takeaway
Confirmed approaches are data-driven colour remaps layered over fixed art: gradient maps per biome (Dead Cells), a set of artist-authored LUTs plus an ambient gradient (Graveyard Keeper), ambient tone under deferred lights (Eastward), and a per-level darkness flag (Nuclear Throne).

### Cited Findings
- Dead Cells: swap the gradient map to recolour a biome's backgrounds; it was used to fix a biome that clashed with its neighbour ("we were easily able to change the gradient map and voila, it's a completely different feel"). Per-level variables also include "color of the lighting and shaders", smoke, water, mist and vegetation density. [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Dead Cells: lighting lets them "change the entire ambience of our levels without having to redraw all of the elements in the decor." [P-high] — [80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells)
- Dead Cells palette rules: complementary palettes for confined interiors, analogous palettes outdoors; saturation pushed mainly in the midtones. [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Graveyard Keeper: LUTs change by time of day or world zone; 10 LUTs were authored by starting from the neutral LUT and applying the artist's colour layers to it. [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Eastward: deferred shading lets the designer add lights and tweak ambient tones to affect mood. [P-snippet; attribution caveat as in section 1] — [Red Bull interview](https://www.redbull.com/my-en/eastward-interview)
- Nuclear Throne: darkness is on or off per level via `TopCont.darkness`; the base darkness colour is whatever the surface is cleared to. [Mod-doc, high] — [NTT GML docs](https://yal.cc/r/17/ntt/gml/)
- Octopath Traveler II: dynamic day and night lighting was cited by Acquire as a major visual improvement. [P-snippet] — [Unreal Engine interview](https://www.unrealengine.com/en-us/developer-interviews/octopath-traveler-ii-builds-a-bigger-bolder-world-in-its-stunning-hd-2d-style)

### Inferences
- Both Dead Cells and Graveyard Keeper keep mood in a small texture asset (gradient map / LUT) that an artist edits, rather than in code or per-sprite palettes.

### Gaps
- No source found on per-floor ambient colour or grading in Enter the Gungeon, Blazing Beaks, Wizard of Legend, Archvale, Tiny Rogues or Hyper Light Drifter.
- How Graveyard Keeper blends between LUTs over time is not described.

## 4. How are bullets and enemies kept readable in dark or strongly lit rooms?

### Takeaway
The only explicit developer statements are from Dead Cells (threats get the highest saturation, contrast and brightness; backgrounds are tuned via normal-map layer opacity) and Bloodless (characters and accent colours are exempt from lighting). Nuclear Throne's structure keeps bloom separate from darkness.

### Cited Findings
- Dead Cells: "the background of the levels and the collisions have to contrast as much as possible"; enemies, projectiles and spells are "treated with high levels of saturation, contrast and brightness"; points of interest get "a higher level of brightness". [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Dead Cells: hand-painting normal maps lets them "improve the legibility of a background by tweaking the opacity parameters of the various layers." [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Dead Cells: only backgrounds and decorations are described as normal-mapped and lit; characters come from the 3D-to-sprite pipeline. [P-high] — [80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells)
- Bloodless (off-list): five accent colours "were not affected by lighting", and "Characters were always flat black and white, with some details using the accent colors." [P-high; Antônio Rivero, lead programmer] — [Game Developer deep dive](https://gamedeveloper.com/art/deep-dive-behind-the-starkly-stylish-art-direction-of-bloodless)
- Nuclear Throne: projectile bloom is drawn in its own pass; the darkness surface can be cleared to a lighter value so fully dark areas remain visible. [Mod-doc, high] — [NTT GML docs](https://yal.cc/r/17/ntt/gml/)
- Animal Well: Basso rejected smooth point-light gradients because they clash with pixel art, moving to an edges-highlighted rim-light look. [P-high] — [Game Developer](https://gamedeveloper.com/design/why-animal-well-s-home-brewed-engine-was-key-to-its-success)

### Inferences
- A recurring pattern in the sourced games is that gameplay-critical sprites are either not lit at all (Bloodless) or drawn brighter/more saturated than anything the lighting produces on scenery (Dead Cells). Whether Dead Cells' enemies receive the dynamic lights at all is not stated.
- Whether Nuclear Throne's bloom pass is drawn after (above) the darkness surface is not stated in the docs; if it is, bullets would stay bright in dark levels, but this is unverified.

### Gaps
- No developer statement found for any twin-stick roguelike on bullet readability under lighting (Gungeon, Blazing Beaks, Archvale, Tiny Rogues, Wizard of Legend).
- The Bloodless article does not discuss readability explicitly; the exemption is described as an art-direction rule.

## 5. Which games restrict lit results to the hand-drawn palette?

### Takeaway
No game on the requested list was confirmed to use palette-indexed lighting. The clear shipped example found is Bloodless (seven-shade ramp, Bayer dither, accents exempt), with partial relatives in Nuclear Throne (stepped darkness), Animal Well (thresholded fluid colours, posterised highlights) and Dead Cells (gradient-mapped backgrounds, which is colouring rather than lighting).

### Cited Findings
- Bloodless (Unity): "a maximum of 12 colors on the screen at once"; scenery uses "a palette of seven colors that served as the shades from lighter to darker", each environment object using "up to five colors from the seven"; plus five accent colours "not affected by lighting". [P-high] — [Game Developer deep dive](https://gamedeveloper.com/art/deep-dive-behind-the-starkly-stylish-art-direction-of-bloodless)
- Bloodless: the first prototype "just use[d] lighting to alternate between black and white pixels"; the final dither is "a classic Bayer pattern, which makes it very 'pixel-y.'" The team cites Hell is Other Demons as inspiration for dithering on light borders. [P-high] — [Game Developer deep dive](https://gamedeveloper.com/art/deep-dive-behind-the-starkly-stylish-art-direction-of-bloodless)
- Nuclear Throne: darkness is applied in discrete steps (white / gray / black regions of the subtractive surface) drawn as hard circles. [Mod-doc, high] — [NTT GML docs](https://yal.cc/r/17/ntt/gml/)
- Animal Well: fluid-sim output is thresholded "to fit in with the rest of the pixel art"; press narration mentions Basso "painting more highlights and posterization effects over backgrounds and sprites." [P-high for the first quote; Secondary for the second] — [PlayStation Blog](https://blog.playstation.com/?p=367113); [Game Developer](https://gamedeveloper.com/design/why-animal-well-s-home-brewed-engine-was-key-to-its-success)
- Dead Cells: grayscale background art is mapped through a gradient texture, i.e. a 1D ramp lookup controls final colour. [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Sea of Stars is described by a reviewer as explicitly avoiding palette swaps in favour of real cast shadows. [Secondary, medium; search excerpt] — [Sabotage press kit (context)](https://sabotagestudio.com/presskits/sea-of-stars)
- Non-shipped reference implementations that surfaced (tools, not games): LutLight2D, a Unity shader that picks replacement colours from gradient-ramp LUTs according to brightness in a lighting texture; and an "Indexed Color Lighting" feature in the Pixavoxet tool. [Secondary; tool pages, not read in full] — [LutLight2D](https://github.com/unitycoder/LutLight2D); [Pixavoxet devlog](https://satellitemoss.itch.io/pixavoxet/devlog/67738/v107a-indexed-color-lighting)

### Inferences
- Bloodless shows that ramp-index lighting is shippable when the palette is designed for it from the start (one shared 7-step ramp for all scenery). No source was found for the harder case of many independent hue-shifted ramps.
- Graveyard Keeper, Dead Cells, Eastward and Celeste all describe light as a colour applied to the art (multiply/normal-mapped shading), with no mention of snapping results back to the palette.

### Gaps
- No shipped top-down shooter with palette-indexed lighting was found.
- Hell is Other Demons is named only as an inspiration in the Bloodless article; its own implementation was not researched.
- The Bloodless article does not give shader details of how light level maps to ramp index.

## 6. Stated lessons, regrets and costs

### Takeaway
The stated costs are almost all about art pipeline and per-light CPU work: hand-made normal maps are a per-asset tax (Dead Cells, Graveyard Keeper, Eastward, Animal Well), Unity's 2D normal-map path was called "very costly" (Bloodless), and Sea of Stars spent one programmer for five years on lighting.

### Cited Findings
- Celeste: the geometrically "correct" visibility-mesh approach was abandoned for bugs, precision issues and CPU cost; the simpler cut-out approach plus atlas packing was "a lot faster" with "only a minor hit to the GPU". Low resolution (320x180) is what makes packing 256 lights in one texture practical. No timings are given. [P-high] — [Noel Berry](https://noelberry.ca/posts/celeste_lighting)
- Graveyard Keeper: the per-object shadow selection is admittedly expensive ("it's not the quickest way considering how much math is involved"); rotating shadows in the vertex shader was the mitigation; the author would use Unity's Jobs System today; long objects like fences give poor shadows ("Not ideal"). [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Graveyard Keeper: normal maps are made per sprite by painting four directional light passes and merging them. [P-high] — [Cherkasov](https://www.gamedeveloper.com/programming/graveyard-keeper-how-the-graphics-effects-are-made)
- Dead Cells: normal maps are hand-painted rather than plug-in generated, to control volumes and legibility. [P-high] — [Motion Twin art deep dive](https://gamedeveloper.com/production/art-design-deep-dive-giving-back-colors-to-cryptic-worlds-in-i-dead-cells-i-)
- Eastward: bump maps are hand-painted "one by one"; "It took an incredibly long time". [P-high] — [Game Developer](https://www.gamedeveloper.com/art/eastward-s-creators-share-insights-on-making-pixel-art-adventures)
- Sea of Stars: lighting was one person's full-time job for five years and every asset had to meet the pipeline's technical needs. [P-high] — [MobileSyrup](https://mobilesyrup.com/2023/09/11/sea-of-stars-level-design-sabotage-studio-thierry-boulanger-interview/)
- Bloodless: "the normal maps in Unity's 2D pipeline are very costly"; lesson: "test out the performance of all these features earlier... we might have been able to avoid using them". [P-high] — [Game Developer deep dive](https://gamedeveloper.com/art/deep-dive-behind-the-starkly-stylish-art-direction-of-bloodless)
- Animal Well: owning the engine made a late rendering change (the rim-light shader) feasible; Basso's complaint about off-the-shelf engines was "a lot of bloat and were laggy". [P-high for quotes] — [Game Developer](https://gamedeveloper.com/design/why-animal-well-s-home-brewed-engine-was-key-to-its-success)
- Children of Morta: the cost flagged in the postmortem is hand-drawn animation volume and supporting three consoles, not lighting specifically. [P-high] — [Game Developer postmortem](https://gamedeveloper.com/design/postmortem-children-of-morta)
- Moonlighter: chose no dynamic lighting at all and shipped on Switch; the interview does not frame this as a performance decision. [P-high] — [80.lv](https://80.lv/articles/moonlighter-building-pixel-art-preparing-for-switch/)
- Enter the Gungeon: a community optimisation mod claims large CPU savings from speeding up the stock occlusion calculations and light culling, implying those are non-trivial CPU costs in the shipped game. [Secondary (mod author's claim), medium] — [Gungeon Go Vroom](https://thunderstore.io/c/enter-the-gungeon/p/CaptainPretzel/Gungeon_Go_Vroom)

### Inferences
- Every source that uses normal maps describes them as hand-authored; none reports success with automatic generation.
- The two mask-based systems (Celeste, Nuclear Throne) report no art-pipeline cost at all, only programming effort.

### Gaps
- No console performance numbers for lighting were found for any game.
- No stated regrets were found from the twin-stick roguelike developers (Dodge Roll, Vlambeer, Applava, Contingent99, idoz, RubyDev).
- Nuclear Throne's cost of the darkness surface is not discussed in the mod docs.
