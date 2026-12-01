# Palette-constrained dynamic lighting techniques for 2D pixel art

Notes compiled 2026-11-25. Confidence tags: **[High]** = read on the primary page; **[Med]** = seen only in a search-result excerpt of the cited page, or a secondary source; **[Low]** = forum anecdote or unattributed practitioner advice.

Fetch failures that shape these notes (the writer should not assume these were read): the TIGSource post by Lucas Pope (HTTP 403), doomwiki.org pages (HTTP 403), zdoom.org wiki (socket error), and both slembcke.net 2D lighting articles (body did not load). Claims from those sources below come from search excerpts only and are tagged [Med].

## 1. Palette or ramp-based lighting: documented implementations and how they handled coloured light

### Takeaway
Every classic indexed-colour renderer solved lighting the same way the prototype does: a precomputed 2D table indexed by (palette colour, light level) that returns another palette colour, with 32 to 64 light levels. Coloured light was never computed at runtime in those engines; it was done by swapping in a whole alternate table (a tinted colormap or palette swap), which is the direct ancestor of "one ramp set per light colour".

### Cited Findings
- Doom's COLORMAP lump holds 34 maps that remap the 256-colour palette to darker versions of itself; the first 32 are light levels, map 32 is the invulnerability effect and map 33 is all black. [Med] — [Doom Wiki: Colormap](https://doomwiki.org/wiki/Colormap)
- In Doom the map is not chosen from sector light alone: the engine computes a COLORMAP index from sector light level and then darkens with distance ("light diminishing"). [Med] — [Doom Wiki: Light diminishing](https://doomwiki.org/wiki/Light_diminishing)
- Quake's `colormap.lmp` is a 256 x 64 table (16,384 bytes): for each palette colour, 64 shades, each a palette index. Shade 0 is double brightness, shade 32 is the original colour, shade 63 is black. So Quake's table goes brighter than the authored colour as well as darker. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- Quake "fullbright" colours are palette entries whose colormap column repeats the same index in all 64 shades, so lighting never changes them; they are used for fire and glowing lights. This is emissive handling done purely in the lookup table, with no mask. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- The page is internally inconsistent on how many fullbrights there are: it says "the last 32 palette entries" but gives indices 240-255, which is 16. Treat the count as unconfirmed. [High that the inconsistency exists] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp); a GameDev.net blog recalls 16 [Med] — [GameDev.net: Let There Be Lightmaps](https://gamedev.net/blogs/entry/1513727-let-there-be-lightmaps)
- The public-domain colormap generator on that page builds each shade by scaling RGB by the shade's brightness and then picking the nearest palette colour by plain squared RGB distance, with no luminance weighting. This is "nearest-palette quantisation after RGB lighting", baked offline into a table. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- GLQuake ignores the colormap and therefore lost fullbright support; later engines hard-code which palette entries are fullbright. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- Original Quake lighting was monochrome under a 256-colour limit; coloured lighting is listed as a later improvement. [Med] — [Valve Developer Wiki: Software renderer](https://developer.valvesoftware.com/wiki/Software_renderer)
- Quake 2's software renderer still used a 256-colour palette and resampled its (RGB) lightmaps to greyscale for that renderer, i.e. id's own answer to coloured light plus palette was to drop the colour. [Med] — [Fabien Sanglard: Quake 2 software renderer](https://fabiensanglard.net/quake2/quake2_software_renderer.php)
- Community software Quake engines (Qbism, Engoo) later added coloured lighting to the paletted renderer. [Med] — [VOGONS thread](https://www.vogons.org/viewtopic.php?p=365777); [Engoo repository](https://github.com/Blzut3/Engoo)
- Build engine (Duke Nukem 3D, Blood, Shadow Warrior) PALETTE.DAT contains the 256-colour palette, a count of shade tables, the shade tables (256 bytes each, palette index to darker palette index), and a 256 x 256 translucency table that returns the blended palette index for any two palette indices. A well-formed file is 74,498 bytes, which implies 32 shade tables. [High] — [EDuke32 Wiki: Palette data files](https://wiki.eduke32.com/wiki/Palette_data_files)
- The Build translucency table was authored for 33% blend and "doubles as 66% when the two colors are swapped". This is a palette-closed blend operator: any two palette colours blend to a third palette colour by lookup. [High] — [EDuke32 Wiki: Palette data files](https://wiki.eduke32.com/wiki/Palette_data_files)
- Build's LOOKUP.DAT holds palette swaps: each is an index byte plus a 256-byte remap table; Duke Nukem 3D ships 25. A swap whose entries are all 0 remaps the object to black. [High] — [EDuke32 Wiki: Palette data files](https://wiki.eduke32.com/wiki/Palette_data_files)
- Changing a Build base palette forces regeneration of the shade and blend tables; forum users report tooling gaps for doing so. [Low] — [Duke4.net: Raw palette resources](https://forums.duke4.net/topic/9716-raw-palette-resources/)
- A modern GPU equivalent exists as an MIT-licensed Unity shader: each palette colour gets its own hand-authored gradient (a row in a PNG "ramps" file running from the original colour to its darkest shade), these are baked to LUT textures, and brightness from the 2D light texture selects the replacement colour. The author describes it as colour replacement that keeps the original palette. Interpolated blending between entries is available for smooth transitions. [High] — [NullTale/LutLight2D](https://github.com/NullTale/LutLight2D)
- That shader's README describes selection only by brightness; it does not mention coloured lights. [High that it is absent from the README] — [NullTale/LutLight2D](https://github.com/NullTale/LutLight2D)
- A small itch.io devlog describes the other family: the floor shader decides whether a pixel should shift brighter or darker from the light, then compares the pixel against every palette colour and swaps it for a brighter or darker palette entry; hard light edges come from a custom hard-edged light texture. No code, colour space or distance metric is given. [High on what the post says] — [itch.io devlog: Toon lighting](https://itch.io/devlog/700964/devlog-3-toon-lighting.amp)
- A modular Godot shader separates quantise, dither, adjustment and palette stages and can snap its dither to world or local coordinates. [Med] — [Godot Shaders: Arbitrary Color Reduction and Palette Ordered Dithering](https://godotshaders.com/shader/arbitrary-color-reduction-ordered-dithering/)

### Inferences
- The prototype's (ramp, step) table is a compressed form of the Doom/Quake/Build table. Classic tables are indexed (colour, light) and return a colour; a ramp table factors the colour axis into ramp identity plus position. The classic engines show two useful extensions the prototype may lack: Quake's range above the authored colour (shade 0 = 2x), and fullbright rows that ignore light.
- Classic engines offer three distinct coloured-light precedents: (a) drop the colour (Quake 2 software); (b) select an alternate whole table per region (Build palette swaps, and by reputation Boom/Hexen coloured colormaps, see Gaps); (c) a palette-closed blend table (Build translucency). None computed per-pixel RGB coloured light and then re-quantised at runtime.
- Precedent (b) maps cleanly onto "different lighting per room depending on materials": a per-room choice of table is exactly what a per-sector colormap was.
- Offline nearest-colour baking (the Quake generator) and hand-authored ramps (LutLight2D) are two ways to fill the same table. The table lookup at runtime is identical, so the shader need not change when the authoring method does.

### Gaps
- How Doom-family engines did coloured sector lighting (Boom coloured colormaps, Hexen fog, Strife) could not be read: [Doom Wiki: Colored lighting](https://doomwiki.org/wiki/Colored_lighting) returned HTTP 403 and the ZDoom wiki timed out. The page exists and is the right source; nothing from it is cited here.
- How Build combines shade and palette swap at render time (and which swaps act as coloured "lighting" tints) is not described on the EDuke32 file-format page, and Fabien Sanglard's [Build engine internals](https://fabiensanglard.net/duke3d/build_engine_internals.php) article does not cover palettes at all (verified by fetch).
- No SNES/GBA-era sources were found or searched for specifically (colour math / colour window, palette-swap-per-scanline). No claims are made about them.
- The mechanism of coloured lighting in Qbism/Engoo was not read; only their existence is sourced.

## 2. Coloured light under a palette constraint: options, costs and failure cases

### Takeaway
No source found compares these options head to head; what exists is precedent for each piece. The sourced facts support table-driven approaches (alternate ramp tables per light colour or per room, or an offline-baked nearest-colour table) over runtime nearest-colour search, and support OKLab over RGB as the metric when baking.

### Cited Findings
- Alternate-table precedent: Build ships 25 full 256-entry remap tables alongside 32 shade tables, at 256 bytes each. Whole-table swapping is cheap in memory. [High] — [EDuke32 Wiki: Palette data files](https://wiki.eduke32.com/wiki/Palette_data_files)
- Baked nearest-colour precedent: Quake's colormap generator quantises scaled RGB to the nearest palette entry using unweighted squared RGB distance. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- Runtime nearest-colour precedent: the toon-lighting devlog compares each pixel against every palette colour in the shader. [High] — [itch.io devlog: Toon lighting](https://itch.io/devlog/700964/devlog-3-toon-lighting.amp)
- Oklab is designed for image processing tasks including smooth, even transitions between colours and changing saturation without shifting perceived hue or lightness. Reported RMS errors (lower is better): lightness 0.20 for Oklab versus 1.70 CIELAB and 11.59 HSV; chroma 0.81 versus 1.84 and 3.38; hue 0.49 versus 0.69 and 1.10. [High] — [Björn Ottosson: Oklab](https://bottosson.github.io/posts/oklab/)
- HSV's hue gradient is uneven in lightness (yellow, magenta and cyan read much lighter than red and blue), and CIELAB, CIELUV and HSV shift toward purple when blending blue with white; Oklab is presented as avoiding both. [High] — [Björn Ottosson: Oklab](https://bottosson.github.io/posts/oklab/)
- Conversion from linear sRGB is one 3x3 matrix, a cube root per channel, and a second 3x3 matrix (coefficients on the page; first row of M1 is 0.4122214708, 0.5363325363, 0.0514459929). [High] — [Björn Ottosson: Oklab](https://bottosson.github.io/posts/oklab/)
- Caveats stated by the author: the lightness and chroma test sets were generated with CAM16 rather than human experiments; JzAzBz has slightly lower hue error (0.43); the model assumes normal well-lit viewing. The post does not define a colour-difference formula for Oklab. [High] — [Björn Ottosson: Oklab](https://bottosson.github.io/posts/oklab/)
- Hue-shifted ramps (shadows drifting toward blue and lower saturation, highlights toward yellow and higher saturation) are standard pixel-art practice, and tools generate them parametrically. [Med] — [Ziva: Pixel art palette generator](https://ziva.sh/tools/pixel-art-palette-generator); [Slynyrd: Pixelblog 1, Color Palettes](https://www.slynyrd.com/blog/2018/1/10/pixelblog-1-color-palettes); [chickensoft-games/PalettePainter](https://github.com/chickensoft-games/PalettePainter)
- Practitioner caveat: there are no firm rules for hue shifting, and applying it mechanically can oversimplify the actual light in a scene. [Low] — [Aseprite community: Designing a palette](https://community.aseprite.org/t/designing-a-palatte-advice-needed/11637)

### Inferences
The following option analysis is my reasoning from the facts above, not something a source states.

- **One ramp set per light colour (alternate tables).** Cost: authoring grows as (ramps x light colours); runtime is one extra table index. Failure cases: where two differently coloured lights overlap there is no defined result, so one must win or the pixel must dither between tables; a continuously coloured light (an explosion fading orange to red) needs discrete table steps. Best fit: a small fixed set of light colours (for example neutral, warm fire, cool magic) and per-room ambient.
- **3D table indexed by (ramp, step, light hue).** This is the same as the above stored as a single texture. With R ramps, S steps and H hues the table has R x S x H entries, so even 32 ramps x 8 steps x 8 hues is only 2,048 texels. The cost is authoring or baking, not memory. Failure case: hue alone is not enough, light saturation and the mix between a coloured light and neutral ambient need either another axis or a dither between "neutral" and "tinted" slices.
- **Blending toward a light-tinted ramp.** Dithering between the neutral ramp's result and a tinted ramp's result, weighted by how much of the light at that pixel is coloured, keeps every output pixel on the palette and handles partial tint. Cost: two lookups and a second dither threshold. Failure case: two dithers (step and tint) on the same pattern correlate and produce visible moire; they need decorrelated thresholds (for example different offsets into the pattern).
- **Nearest-palette quantisation after RGB lighting.** Runtime search over the palette is O(palette size) per pixel and, more importantly, breaks ramp intent: a lit brown can snap to a skin tone or a grey from an unrelated ramp, and a pixel can flicker between two unrelated colours as a light flickers. Baking it offline into the table (the Quake approach) removes the cost but not the cross-ramp jump unless candidates are restricted. Using OKLab distance rather than RGB should reduce bad matches given Ottosson's lightness and hue figures, but it cannot invent a colour the palette lacks: a strongly red light on a green ramp has no good answer in a small palette.
- **Hue-shifted ramps (warm light, cool shadow built in).** Zero runtime cost, and it is what the art already does. Failure case: the ramp bakes in one light temperature, so a cool light pushing a pixel up a warm-topped ramp looks wrong. It gives "coloured" light only for the dominant light colour of the game.
- A pragmatic combination suggested by the precedents: hue-shifted ramps as the default; a per-room ambient table choice (Build/Doom style) for materials and mood; a small number of tint slices for coloured lights, baked offline with OKLab nearest-colour restricted to a hand-approved candidate set per ramp, then hand-corrected.

### Gaps
- No source was found that implements or evaluates a (ramp, step, hue) table or tinted-ramp dithering for 2D pixel art. The trade-offs above are inferred.
- No source quantifies how OKLab versus RGB nearest-colour matching differs on small (16 to 64 colour) palettes.
- LutLight2D may support coloured light in code even though its README is silent; the source was not read.

## 3. Dithering for light falloff: ordered, blue noise, stability and anchoring

### Takeaway
The best-documented lesson is from Return of the Obra Dinn: a dither pattern fixed to the screen appears to swim over moving content, and the fix is to anchor the pattern to something that moves with the scene. For a 2D game whose camera only translates, that anchoring is a single offset; the hard part of Pope's problem (camera rotation in 3D) does not arise.

### Cited Findings
- Obra Dinn renders internally in 8-bit greyscale and converts to 1-bit in a post-process pass, using two patterns for different cases: an 8x8 Bayer matrix for a smoother range of shades and a 128x128 blue-noise field for less ordered output. [Med, from a search excerpt of the post; the page itself returned 403] — [Lucas Pope, TIGSource devlog, post 1363742](https://forums.tigsource.com/index.php?topic=40832.msg1363742#msg1363742)
- Sony's blog post by Pope contrasts standard screen-mapped dithering with the game's more stable sphere-mapped dither. [Med, search excerpt] — [PlayStation Blog](https://blog.playstation.com/?p=217693)
- Commenters with relevant experience note that ordered patterns let each pixel be computed independently in a shader, whereas error diffusion is non-local, hard to do on a GPU, and would likely break frame-to-frame stability. [Low, forum] — [Hacker News discussion](https://news.ycombinator.com/item?id=42084080)
- A developer who worked on 1-bit dithering for a 2D scrolling game says that team likely did not pin the pattern to the scene offset and that scrolling levels may have twinkled as a result. [Low, forum recollection, self-described as uncertain] — [Hacker News discussion](https://news.ycombinator.com/item?id=42084080)
- A commenter claims blue noise resembles error diffusion visually but preserves detail only as well as Bayer. [Low] — [Hacker News discussion](https://news.ycombinator.com/item?id=42084080)
- For still images, blue noise looks best, interleaved gradient noise is in the middle and white noise is worst; blue noise generally has to be precomputed as a texture. [High] — [Alan Wolfe: Animating noise for integration over time](https://blog.demofox.org/2017/10/31/animating-noise-for-integration-over-time/)
- Animating any of those by swapping the pattern each frame makes each pixel's sequence over time white noise. Adding the golden ratio per frame to a blue-noise texture introduces low-frequency content and lowers its spatial quality; it does not give more blue-noise textures for free. [High] — [Alan Wolfe: Animating noise for integration over time](https://blog.demofox.org/2017/10/31/animating-noise-for-integration-over-time/)
- Spatiotemporal blue noise textures exist that are blue both per frame and per pixel over time, but their temporal benefit is lost for pixels under motion, where they act as purely spatial blue noise. Bayer does not consider the time axis at all. [Med, search excerpt] — [NVIDIA: Spatiotemporal blue noise, part 1](https://developer.nvidia.com/blog/rendering-in-real-time-with-spatiotemporal-blue-noise-textures-part-1); [UCSD paper](https://cseweb.ucsd.edu/~ravir/stbn.pdf)
- A shader that does palette-ordered dithering offers snapping the pattern to world or local coordinates as an option. [Med] — [Godot Shaders](https://godotshaders.com/shader/arbitrary-color-reduction-ordered-dithering/)

### Inferences
- In a translate-only 2D camera, world anchoring means indexing the dither matrix with (screen pixel + camera position in virtual pixels) instead of the screen pixel. If the camera moves in whole virtual pixels this is exact and the pattern is locked to the floor. If the camera moves in sub-pixel steps at the 480x270 level, the pattern (and the art) must be snapped to the same grid or the dither will crawl.
- World anchoring fixes swimming under camera motion but not under light motion: a moving or flickering light changes which thresholds are crossed, so the dither boundary still animates. That is inherent and usually reads as intended (the light is moving). Flicker amplitude should be kept either below one ramp step or clearly above it so the boundary does not chatter between two states every frame.
- Temporal dither animation (changing the pattern per frame) is aimed at renderers that accumulate over time. With no temporal accumulation and a low-resolution target, a static world-anchored pattern is the stable choice; Wolfe's and NVIDIA's results both say animated patterns only pay off when frames are integrated.
- Bayer versus blue noise at 480x270: Bayer gives a regular cross-hatch that reads as deliberate pixel-art dithering and has only 16 (4x4) or 64 (8x8) threshold levels; blue noise avoids the grid look but reads as grain or film noise, which may clash with hand-placed dither in the sprites. Pope shipping both, per material, suggests this is an art choice rather than a technical one.
- Entity-anchored dither (pattern fixed to a sprite) would stop the pattern sliding across a moving character but creates seams where the character's pattern meets the floor's. No source evaluated this for 2D.

### Gaps
- Pope's actual stabilisation method (the sequence of attempts and the final mapping) could not be read. Only the facts above are sourced; the report writer should cite the TIGSource post directly and have it checked by hand before describing the method in detail.
- No source measured how dithered light falloff reads at roughly 480x270 specifically, or compared Bayer matrix sizes (2x2, 4x4, 8x8) for light bands at that scale.
- No direct comparison of animated Bayer against blue noise for flicker was found.
- Christoph Peters's blue-noise material was not consulted.

## 4. Emissive handling: keeping glowing things bright while they light their surroundings

### Takeaway
Two documented mechanisms exist: mark colours as immune to lighting in the table itself (Quake fullbrights), or carry a per-pixel emission mask alongside the sprite. Bloom in the sources is always mask-or-threshold driven; no source found describes a palette-limited or pixel-crisp bloom.

### Cited Findings
- Quake fullbright: reserve palette entries whose lookup column is constant across all light levels; anything drawn in those colours is unlit. Used for fire and glowing lights. [High] — [Quake Wiki: palette.lmp](https://quakewiki.org/wiki/palette.lmp)
- When moving that idea to a GPU pipeline, the suggested equivalents are an emission map or a single-channel mask, because palette-index fullbright only exists in indexed-colour rasterisers. [Low, forum] — [Godot Forums: Quake style fullbright colors](https://godotforums.org/d/39282-quake-style-fullbright-colors/19)
- With an emission map, emitted intensity is the pixel's RGB intensity multiplied by the mask value (0 to 1); without one, bloom follows raw pixel brightness and whole bright sprites glow. [Med] — [Mega Cat Studios: Unity bloom and emission maps](https://megacatstudios.com/blogs/game-development/unity-bloom-post-processing-emission-maps)
- Unity's 2D pixel-art lighting course uses an emissive shader that multiplies a sprite's emission map by an emission colour to decide which areas glow and how strongly. [Med] — [Unity Learn: Add emission shaders](https://learn.unity.com/tutorial/add-emission-shaders)
- In threshold bloom, pixels above a luminance threshold bloom in screen space. [Med] — [Unity post-processing manual: Bloom](https://docs.unity3d.com/Packages/com.unity.postprocessing@3.0/manual/Bloom.html)

### Inferences
- The prototype already has the hook Quake used: the colour-to-ramp table. A "ramp" of length one (or a flag bit in the table entry) makes any colour fullbright with no extra texture and no extra draw pass. The cost is that emissive-ness is per colour, not per pixel: a colour cannot be emissive on a bullet and lit on a wall. Reserving a few palette entries as emissive duplicates solves that at the cost of palette slots, exactly as Quake did.
- A per-pixel mask needs either a second render target or a spare channel. If sprites are drawn opaque with alpha unused in the scene buffer, the alpha channel can carry the emissive flag at no extra target cost. This is an inference; no source describes it.
- Unlit rendering and light emission are separate: the emissive flag stops the bullet being darkened, and a light entry (or light sprite) at the bullet's position lights the floor. They should be authored together but are two mechanisms.
- A glow that stays on-palette can be had without bloom: draw a halo into the light buffer rather than the colour buffer. The halo then raises nearby pixels up their own ramps with the same dither as every other light, so it is automatically palette-limited and pixel-crisp. Conventional bloom (blur then add in RGB) produces off-palette gradients by construction and would need to be applied before the palette resolve to stay on palette.

### Gaps
- No source was found for "pixelated bloom" or palette-limited glow as a named technique with code. The Godot forum thread on pixel glow in the results was not read.
- No shmup or bullet-hell specific write-up on emissive bullets with dynamic light was found.

## 5. Fire and flicker: animated lights, cookies and cheap fake light

### Takeaway
The cheapest documented light is a pre-drawn falloff sprite stamped additively into a light buffer; shaped lights and cookies are simply different sprites. I found no dedicated source on flicker functions for 2D fire, so that part is inference.

### Cited Findings
- Hard-edged or shaped light falloff can be had by giving a 2D point light a custom texture rather than a smooth radial gradient. [High] — [itch.io devlog: Toon lighting](https://itch.io/devlog/700964/devlog-3-toon-lighting.amp)
- A shipped Vita/PC game drew circular lights as quads sampling a shared falloff texture and beam-shaped lights as quad strips expanded by each light's reach, all into one buffer in one draw call. [High] — [Game Developer: A high-performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Lights rendered as additive sprites into a screen-sized buffer handle overlap correctly, and cost about the same as any other sprite. [Low, forum] — [Godot Forum: fake light and optimising 2D lighting](https://forum.godotengine.org/t/creating-fake-light-that-works-with-canvas-modulate-optimizing-lighting-in-2d/142438)
- An overlay-style fake light (opaque coloured sprites overlaid on the scene) mixes colour but does not brighten where lights overlap. [Low, forum] — [Godot Forum: fake light and optimising 2D lighting](https://forum.godotengine.org/t/creating-fake-light-that-works-with-canvas-modulate-optimizing-lighting-in-2d/142438)
- Additive sprite lights cannot have shadows or normal maps in Godot's built-in pipeline. [Low, forum; search excerpt] — [Godot Q&A](https://ask.godotengine.org/t/perfomance-issues-using-light2d-with-normal-maps/7096)

### Inferences
- With a ramp shader, flicker is quantised: intensity changes only matter when they move a dither threshold or a ramp step. Small smooth noise on radius makes the dithered edge shimmer; a few discrete radius or intensity states (animated like a sprite, 2 to 4 frames) will look more like hand-animated pixel-art fire and is trivially cheap.
- A light "cookie" in this pipeline is just the sprite drawn into the light buffer. Animated cookies (a flame-shaped falloff with 3 or 4 frames) cost nothing beyond the sprite sheet.
- Pre-drawn additive glow sprites drawn straight into the colour buffer (no lighting pass) leave the palette unless the glow is itself drawn in palette colours with alpha-tested, dithered edges. Routing the same sprite into the light buffer gets the same visual with the palette guarantee.
- Map-placed fires are static lights: their contribution can be drawn once into a cached light layer per room and only the flicker modulation applied per frame, if light count ever becomes a concern.

### Gaps
- No source on flicker curves (noise type, frequency, amplitude) for 2D pixel-art fire was found.
- No source on light cookies specifically in 2D pixel art was found.

## 6. Shadows and occlusion in top-down 2D

### Takeaway
Shadows are the expensive, optional part. Documented cheap routes are a 1D polar shadow map per light (shown with 64 lights) and per-light shadow geometry; both couple cost to the number of shadow-casting lights, and one shipped 2D game explicitly dropped shadows to keep a cheap low-resolution light buffer.

### Cited Findings
- 1D shadow mapping: each light owns one row of a texture; the row stores distance to the nearest occluder per angle. One implementation uses about 1024 x 64 (1024 angular samples, 64 lights) and keeps 64 shadow-casting lights active. [High] — [Game Developer: Fast 2D shadows in Unity using 1D shadow mapping](https://www.gamedeveloper.com/programming/fast-2d-shadows-in-unity-using-1d-shadow-mapping)
- Pitfalls of that method: each row covers 540 degrees plus a merge pass to handle wrap-around; interpolating polar depth linearly across a segment gives curved shadows from straight walls, so the segment/ray intersection must be computed per angle; occluders need a dedicated line-segment format, not render geometry. [High] — [Game Developer: Fast 2D shadows in Unity using 1D shadow mapping](https://www.gamedeveloper.com/programming/fast-2d-shadows-in-unity-using-1d-shadow-mapping)
- Soft shadows with that method need multiple samples (PCF); a single-sample alternative via exponential shadow maps blurred along the angle axis is proposed but not implemented. No timings are published; the author says the cost is "minimal within the overall frame budget". [High] — [Game Developer: Fast 2D shadows in Unity using 1D shadow mapping](https://www.gamedeveloper.com/programming/fast-2d-shadows-in-unity-using-1d-shadow-mapping)
- A simpler variant renders occluders to a framebuffer around the light, reduces it to a small 1D lookup (256 x 1) of nearest-occluder distance per angle, then tests fragments against it. [Med, search excerpt] — [mattdesl: 2D pixel perfect shadows](https://github.com/mattdesl/lwjgl-basics/wiki/2D-Pixel-Perfect-Shadows)
- A circular shadow-mapping write-up maps a circle onto a 1D texture with a fast atan2 variant. [Med, search excerpt] — [Alister Chowdhury: 2D circular shadow mapping](https://alister-chowdhury.github.io/posts/20230710-2d-circular-shadow-mapping)
- The no-shadow choice has shipped precedent: the Vita game's lighting system has no shadows, and its author says adding them would cost performance and would likely rule out the low-resolution light buffer. [High] — [Game Developer: A high-performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- A hand-painted-normals pixel-art game used dynamic lights without dynamic shadows. [High] — [Game Developer: Hand-drawn normal maps in The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- An overview of 2D lighting states that forward rendering scales poorly with many lights, deferred 2D lighting scales easily and makes shadows cheaper but complicates multiple materials, and shadows can be rendered at reduced resolution on weak machines. [Med, search excerpt only; the article body did not load] — [slembcke: 2D lighting overview](https://slembcke.github.io/2D-Lighting-Overview)
- Defold's basic 2D lights example lights every sprite by every light in range with no shadows or occluders. [Med, search excerpt] — [Defold: Basic lights 2D](https://defold.com/examples/render/basic_lights_2d)

### Inferences
- For a top-down view with walls drawn in three-quarter perspective, geometrically correct 2D shadows are ambiguous anyway (a wall has a top and a face), which is a reason shipped pixel-art games often skip them. The sourced precedents (two shipped games with dynamic lights and no dynamic shadows) support "no shadows" as a legitimate end state, not just a stopgap.
- A middle option is occlusion only for the few static lights that matter (fires in maps) and none for bullets and pickups. Short-lived small-radius lights rarely benefit from shadows, and the 1D shadow map approach bounds cost by shadow-casting light count (64 rows in the cited example), not total light count.
- Tile-based occlusion is a natural fit for a tile dungeon: a wall mask texture at tile or virtual-pixel resolution lets the shader either block light from crossing walls (short ray march of a few taps through the mask) or simply light walls differently from floor. No source was found evaluating this; cost would be taps per pixel per shadowed light.
- Because the output is quantised to ramp steps and dithered, soft shadow penumbrae would be dithered as well; hard shadows are both cheaper and closer to the style.

### Gaps
- The slembcke.net articles on 2D lighting techniques and hard shadows, which are the most relevant technical overviews, could not be read (pages returned only titles). Their detailed claims on shadow-mask geometry, performance and light fields are not represented.
- No sources on signed distance field shadows for 2D, or on tile-based occlusion, were read. Nothing is claimed about their cost.
- No published timings were found for any 2D shadow method.

## 7. Light accumulation: per-pixel loop over N lights versus a light buffer

### Takeaway
Sources consistently favour stamping lights as sprites into a light buffer for large light counts: cost follows the area each light covers rather than screen pixels times light count, the buffer can be far below screen resolution, and "hundreds" of lights have shipped on handheld hardware this way. The trade is that shadows and directional information become harder.

### Cited Findings
- A shipped system stamps all lights into a separate buffer with one procedural mesh in one draw call, frustum-culls lights before building vertices, and passes the buffer to sprite and particle shaders as a texture sampled by viewport position. Its author describes it as able to render "hundreds of arbitrarily shaped lights"; the game itself has about 30 beam lights on screen. [High] — [Game Developer: A high-performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- That light buffer runs at about 10% of game resolution "without having any artifacts", relying on bilinear sampling; the saving freed fill rate for other effects. No frame timings are given. [High] — [Game Developer: A high-performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Limitations stated: no shadows, and no specular without an additional direction buffer. [High] — [Game Developer: A high-performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Unity's 2D renderer also accumulates lights into light textures, by default at half screen resolution, with smaller sizes trading speed for artefacts. [Med, search excerpt] — [Unity URP manual: Lights 2D intro](https://docs.unity3d.com/Packages/com.unity.render-pipelines.universal@16.0/manual/Lights-2D-intro.html)
- LutLight2D consumes exactly such a light texture: it reads brightness from the 2D renderer's light buffer and uses it to index its ramp LUTs. This is the light-buffer plus ramp-resolve architecture in a public implementation. [High] — [NullTale/LutLight2D](https://github.com/NullTale/LutLight2D)
- Additive blending into the buffer handles overlapping lights; lights then "cost no more than other sprites". [Low, forum] — [Godot Forum](https://forum.godotengine.org/t/creating-fake-light-that-works-with-canvas-modulate-optimizing-lighting-in-2d/142438)
- Forward (per-object, per-light) approaches scale poorly with many lights, while deferred 2D lighting scales easily. [Med, search excerpt] — [slembcke: 2D lighting overview](https://slembcke.github.io/2D-Lighting-Overview)

### Inferences
- Arithmetic for the stated resolution: 480 x 270 is 129,600 pixels. A full-screen loop over N lights does 129,600 x N falloff evaluations per frame regardless of light size: 16 lights is about 2.1 million, 200 lights about 26 million. A light buffer does roughly (sum of each light's covered area): 200 bullets with a 16-pixel radius is about 200 x 804, roughly 161,000 texel writes, around 160 times less work at that count. At this virtual resolution either is affordable on a desktop GPU; the gap matters on integrated or low-end hardware and as counts grow.
- The harder limit on the loop approach is not arithmetic but plumbing: light data must reach the shader as a fixed-size uniform array or a data texture, which caps N and adds a per-frame upload. The buffer approach reuses the sprite batcher the game already has, and bullets that are already sprites can emit their light sprite in the same pass.
- Because the virtual resolution is already tiny, the light buffer can simply be 480 x 270 (one texel per virtual pixel). The 10%-resolution trick depends on bilinear smoothing, which a dither threshold would then turn into stair-steps; at native virtual resolution with nearest sampling the dithered falloff stays pixel-exact.
- Coloured light fits a buffer naturally: an RGB buffer accumulates colour additively; the resolve pass then reduces it to intensity plus a hue or tint index before indexing the ramp table. A single-channel buffer suffices for uncoloured light, and a two-channel (intensity, warmth) buffer is a cheap middle ground for a warm/cool axis.
- A hybrid is reasonable: keep a short uniform loop for a handful of "hero" lights that need shadows or special shapes, and put everything numerous (bullets, pickups, sparks) in the buffer. The resolve pass adds the two before the ramp lookup.
- Accumulation should happen in a linear intensity quantity and be mapped to ramp steps afterwards, so overlapping lights saturate at the top of the ramp rather than wrapping or jumping; the Quake table's headroom above the authored colour (shade 0 = 2x) is the classic way to give overlap somewhere to go.

### Gaps
- No benchmark comparing a shader loop against a light buffer at specific light counts was found; the scaling argument is arithmetic plus qualitative source statements.
- No source specific to bullet-hell light counts was found.
- SDL-specific constraints (render-target and custom-shader capabilities of the rendering API in use) were out of scope and not researched.

## 8. Normal maps for pixel art

### Takeaway
Normal maps are the costliest option in art time and the easiest to get wrong: the one detailed production account reports about three person-months to hand-paint two tilesets, a failed over-detailed first attempt, and a recommendation not to go below 32 x 32 tiles. Generated normals are reported as unreliable on pixel art.

### Cited Findings
- Hand-painting normals for the foreground and background tilesets of a pixel-art game took "about 3 man-months". [High] — [Game Developer: Hand-drawn normal maps in The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- Their first, highly detailed attempt on 32 x 32 tiles was "just a noisy mess"; the fix was to use normals for large forms only, and to prefer chiselled, hard-angled planes over smooth curves (a barrel should read more octagonal than round). [High] — [Game Developer: The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- They advise against tiles smaller than 32 x 32 because there is too little resolution to describe shape, and advise testing on a small sample of foreground, background, props and characters before committing. [High] — [Game Developer: The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- Their view of automatic tools (which they did not adopt): converting colour to height guesses depth from pixel colour and is inaccurate; quick automated normals on pixel art often look worse than the unlit art. [High that this is their stated view] — [Game Developer: The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- Runtime cost was small in their case: two 2K normal maps for the world, dynamic lights, no dynamic shadows. [High] — [Game Developer: The Siege and the Sandfox](https://www.gamedeveloper.com/art/adding-depth-to-2d-with-hand-drawn-normal-maps-in-i-the-siege-and-the-sandfox-i-)
- An academic survey of normal-map generation for pixel art says automatic generation can produce incorrect and unexpected geometry because it derives shape from the shading already painted into the sprite. [Med, search excerpt] — [arXiv 2212.09692](https://arxiv.org/abs/2212.09692)
- A 2025 Eurographics short paper proposes a learned model that generates point and directional light maps directly from RGB pixel-art sprites and reports results close to those from depth or normal maps. [Med, search excerpt; authors' own evaluation] — [Light the Sprite, Eurographics 2025](https://diglib.eg.org/handle/10.2312/egs20251032)
- Per-fragment lighting can break the pixel grid when posterised; snapping only the light position does not fix it because lighting is still evaluated per screen pixel, so per-texel lighting requires changing where lighting is evaluated. [Low, forum; search excerpt] — [Unity Discussions: The quest for efficient per-texel lighting](https://discussions.unity.com/t/the-quest-for-efficient-per-texel-lighting/700574)

### Inferences
- Normal maps pull against the ramp constraint in two ways. They need a light direction, which a simple additive light buffer does not carry (the Vita system's author notes specular would need an extra direction buffer), so they push the design back toward a per-pixel light loop or a second buffer. And they add shading variation inside a tile on top of shading the artist already painted into the ramp steps, which is the "noisy mess" failure reported.
- At 16 x 16 or 24 x 24 tile scale, which is below the 32 x 32 floor recommended by the only production account found, the expected value of normal maps is low. A coarse alternative with most of the benefit is a per-tile or per-material response (walls catch light from below, floors uniformly), which is a table entry rather than a texture.
- The per-texel problem from the Unity thread does not arise when lighting is evaluated at the 480 x 270 virtual resolution and then scaled with nearest filtering; it would arise if lighting were evaluated at output resolution.
- If normals are ever wanted, quantising the N.L term to the ramp's steps (so a tile shows two or three flat facets, not a gradient) is consistent with the "chiselled planes" advice.

### Gaps
- No source states at what point normal-mapped pixel art "stops looking like pixel art"; the nearest evidence is the over-detail failure and the chiselled-planes advice above.
- No runtime cost measurements for normal-mapped 2D lighting were found.
- Common generation tools (the Sandfox article names Sprite DLight, Crazybump and others) were not evaluated first-hand by any source read here.
