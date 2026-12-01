# Switch / Switch 2 performance cost of a full-screen fragment lighting pass, and how to benchmark it without a devkit

Notes compiled 2026-11-25. Confidence tags: **[High]** primary source read directly; **[Med]** reputable secondary source or search-result summary of a primary source that I did not open in full; **[Low]** aggregator, single source, or leak-derived. Anything I could not source is in a Gaps list, not in Cited Findings. Research budget was about 20 tool calls, so several of the suggested sources (Arm best-practice guide body, Adreno/PowerVR guides, MangoHud docs, most game postmortems) were not opened; this is stated where it matters.

Reference arithmetic used throughout (plain arithmetic, no source needed):

| Pass resolution | Fragments | Relative to 480x270 | x32 lights (light evaluations per frame) |
|---|---|---|---|
| 480x270 | 129,600 | 1.0x | 4.15 M |
| 1280x720 | 921,600 | 7.1x | 29.5 M |
| 1920x1080 | 2,073,600 | 16.0x | 66.4 M |
| 3840x2160 | 8,294,400 | 64.0x | 265 M |

---

## 1. Hardware facts: Switch (Tegra X1) and Switch 2 (T239)

### Takeaway
Switch 1 is a 256-lane Maxwell GPU that Nintendo clocks far below Nvidia's reference (768 MHz docked, 307.2 MHz default handheld), and one independent low-level analysis puts it roughly level with Intel HD 530 integrated graphics at the docked clock. Switch 2 (T239, Ampere-class, 1536 CUDA cores, 561 MHz handheld / 1007 MHz docked, 68 to 102 GB/s memory bandwidth) is several times stronger, so Switch 1 handheld is the only one of the two that needs a careful budget for this design. I found no published per-pixel fill-rate or shader-cost guidance from Nintendo or Nvidia for either console; that material is not public.

### Cited Findings

Switch 1 (Tegra X1)
- GPU clock is 768 MHz docked and 307.2 MHz undocked (40% of docked); the Shield Android TV runs the same chip at about 1 GHz. Originates from the December 2016 Eurogamer/Digital Foundry report based on leaked developer documentation, not a Nintendo spec sheet. **[Med, leak-derived but widely corroborated]** — [Wccftech summary of the DF report](https://wccftech.com/nintendo-switch-tegra-x1-run-full-potential-gpu-downclocked-portable-mode-preserve-battery-life/); [Nintendo Life](https://www.nintendolife.com/news/2016/12/eurogamer_report_suggests_nintendo_switch_gpu_runs_60_percent_slower_when_undocked); [GameSpot](https://www.gamespot.com/articles/nintendo-switch-specs-cpu-and-gpu-clock-speeds-rep/1100-6446363/)
- Memory controller runs at 1600 MHz docked and 1331 MHz in the default handheld power mode; developers could opt to retain full memory bandwidth. **[Med]** — [Wccftech](https://wccftech.com/nintendo-switch-tegra-x1-run-full-potential-gpu-downclocked-portable-mode-preserve-battery-life/)
- A later documentation revision added a 384 MHz handheld GPU mode (25% above 307.2 MHz) that not all games use; 307.2 MHz stays the default, and the 1600 MHz memory option became available only in docked "boost mode". **[Med]** — [Nintendo Everything](https://nintendoeverything.com/latest-switch-tech-details-including-new-mode-that-boosts-mobile-clocks-by-25-percent/)
- Stock Tegra X1 is listed with 25.6 GB/s memory bandwidth. **[Med, from search summary of the 2016 coverage]** — [GameSpot](https://www.gamespot.com/articles/nintendo-switch-specs-cpu-and-gpu-clock-speeds-rep/1100-6446363/)
- Low-level analysis (Chips and Cheese, 23 Dec 2023, measured on a real Switch): Maxwell GPU with two SMs, each with four scheduler partitions executing one 32-wide warp per cycle, 256 lanes total; shared memory 64 KB per SM (desktop Maxwell 96 KB); L1 12 KB per two partitions (desktop 24 KB); 256 KB L2 with measured L2 bandwidth 46.1 GB/s (about 60 bytes/cycle at 768 MHz); main-memory latency over 400 ns; 64-bit LPDDR4 bus versus the 128-bit DDR4-2133 bus of the Intel HD 530 system compared. **[High]** — [Chips and Cheese](https://chipsandcheese.com/p/nintendo-switchs-igpu-maxwell-nerfed-edition)
- Same analysis: basic operation throughput is "comparable to the HD 530"; HD 530 generally leads in VkFFT, attributed to its wider memory bus; the Switch iGPU can use most of the LPDDR4 bandwidth while the CPU gets under 10 GB/s from DRAM. Author's conclusion: the Switch iGPU performs comparably to Intel HD 530 in many tests. **[High]** — [Chips and Cheese](https://chipsandcheese.com/p/nintendo-switchs-igpu-maxwell-nerfed-edition)
- Nvidia's Tegra X1 datasheet figure is 1024 FP16 GFLOPS at about 1 GHz (implies packed FP16 at double rate); desktop GM107 (GTX 750 Ti) averages about 1140 MHz, so the low clock is specific to Nintendo's configuration. **[High for the citation, the number is Nvidia marketing]** — [Chips and Cheese](https://chipsandcheese.com/p/nintendo-switchs-igpu-maxwell-nerfed-edition)
- Aggregator figure: 256 shaders, 0.39 TFLOPS FP32 at 0.77 GHz. **[Low, aggregator]** — [gpu-monkey](https://www.gpu-monkey.com/en/gpu-nvidia_tegra_x1_maxwell__nintendo_switch_gpu)

Switch 2 (Nvidia T239); all dated
- Digital Foundry's final-spec report (published mid-May 2025, before the console's launch): custom T239, Ampere-architecture GPU with 1536 CUDA cores (Switch 1: 256, Maxwell); GPU clocks about 1007 MHz docked and 561 MHz handheld, with a listed maximum of 1.4 GHz; 8x Arm Cortex-A78C with two cores reserved for the system; 128-bit LPDDR5; memory bandwidth 102 GB/s docked and 68 GB/s handheld. **[Med: DF is reputable and working from developer documentation; I read it via secondary coverage]** — [Notebookcheck on the DF report](https://www.notebookcheck.net/Digital-Foundry-confirms-Nintendo-Switch-2-specs-with-CPU-GPU-and-surprising-memory-allocation-details.1015981.0.html); [TechRadar](https://www.techradar.com/gaming/report-confirms-full-nintendo-switch-2-specs-heres-what-you-need-to-know); [Nintendo Life](https://www.nintendolife.com/news/2025/05/nintendo-switch-2-final-tech-specs-have-been-confirmed)
- CPU clocks: most coverage gives 998 MHz docked and 1101 MHz handheld with a 1.7 GHz maximum. **[Med]** — [TechRadar](https://www.techradar.com/gaming/report-confirms-full-nintendo-switch-2-specs-heres-what-you-need-to-know); contradicted on which mode gets which clock by [KitGuru](https://www.kitguru.net/gaming/matthew-wilson/the-full-specs-for-switch-2s-nvidia-processor-revealed/) (lists 1101 MHz docked, 998 MHz mobile). Unresolved; check the Digital Foundry original.
- Nvidia (April 2025) officially confirmed DLSS, hardware ray tracing, G-SYNC variable refresh in handheld mode, and claimed "10x the graphics performance" of Switch 1. **[High for the claim being made; the 10x figure is vendor marketing]** — [Nvidia blog](https://blogs.nvidia.com/blog/nintendo-switch-2-leveled-up-with-nvidia-ai-powered-dlss-and-4k-gaming/); [Engadget](https://www.engadget.com/gaming/nintendo/nvidia-confirms-the-switch-2-has-dlss-175033677.html)
- 4K output docked and 120 fps support were part of the April 2025 reveal; DLSS is the route to 4K. **[Med]** — [TechRadar](https://www.techradar.com/gaming/the-nintendo-switch-2-will-feature-dlss-and-ray-tracing-but-we-dont-know-which-games-support-it)
- Nintendo's own spec sheet says only "Custom processor made by NVIDIA"; Nintendo's developers declined to give detailed figures at the April 2025 roundtable. **[Med]** — [Tom's Hardware via Yahoo](https://tech.yahoo.com/articles/nintendo-switch-2-developers-confirm-130009665.html)
- DLSS version is not officially stated; a developer claim of "DLSS 3.1" is unconfirmed; Digital Foundry reportedly identified two DLSS models (a full one and a lighter one for outputs above 1080p). **[Low to Med]** — [TweakTown](https://www.tweaktown.com/news/106963/developer-reveals-the-dlss-version-in-nintendo-switch-2/index.html); [Notebookcheck](https://www.notebookcheck.net/The-Nintendo-Switch-2-reportedly-supports-two-different-versions-of-Nvidia-s-DLSS-offering.1131627.0.html)

### Inferences
- Switch 2 handheld versus Switch 1 handheld, by lanes x clock only: (1536 x 561) / (256 x 307.2) = about 11x. This ignores architecture differences, but it is consistent with Nvidia's "10x" claim. A pass that fits on Switch 1 handheld has an order of magnitude of headroom on Switch 2 at the same output resolution. Note Switch 2 targets larger outputs (1080p handheld panel, up to 4K docked), so the final upscale blit covers 2.25x to 9x more pixels than Switch 1's 720p; the lighting pass itself, if kept at 480x270, does not grow.
- Switch 1 handheld is the binding case. Scaling the aggregator's 0.39 TFLOPS at 770 MHz to 307.2 MHz gives roughly 0.155 TFLOPS FP32 (crude; assumes linear scaling with clock).
- Back-of-envelope for the described pass at 480x270: 4.15 M light evaluations per frame; at roughly 20 to 30 scalar float operations per light (distance, falloff, dither compare, accumulate) that is about 80 to 125 M operations per frame, about 5 to 7.5 GFLOP/s at 60 fps, i.e. on the order of 3 to 5% of the crude 155 GFLOPS handheld figure. Even with a 3 to 5x real-world efficiency penalty this suggests about 1 to 4 ms of GPU time worst case on Switch 1 handheld. Treat this as a hypothesis to test on a proxy, not a result. The same loop at 1280x720 would be 7.1x that and would plausibly consume most or all of a 16.6 ms frame, so "light at 480x270, never at output resolution" is the decision that makes the design viable.
- DLSS is irrelevant to this game: it is a reconstruction upscaler for 3D content with motion vectors; a pixel-art game wants integer/nearest scaling.
- Handheld memory bandwidth is not a concern at this size: a 480x270 RGBA8 target is 0.52 MB, the 512x512 table is 1 MB at RGBA8 (less for single-channel), both small against 20+ GB/s. However the 512x512 table is larger than the Switch 1 GPU's 256 KB L2 if it is RGBA8 (1 MB), so randomly distributed dependent lookups can miss cache; spatially coherent lookups (neighbouring pixels hitting neighbouring texels) will not. See section 2.

### Gaps
- No public Nintendo or Nvidia document gives Switch 1 or Switch 2 fill rate (pixels/s), texture rate, ROP/TMU counts, or shader-cost guidance. Chips and Cheese explicitly did not measure ROP/TMU or fill rates. Platform performance guidance lives in the NDA developer portal and is not public.
- Exact DRAM bandwidth available to the Switch 1 GPU in handheld mode is not published (1331 MHz would imply about 21.3 GB/s by ratio; I found no source stating it).
- Switch 2 screen resolution (1080p handheld, 120 Hz) and launch date (June 2025) are from my background knowledge and the Nvidia blog's general framing; I did not fetch a page quoting them, so verify against Nintendo's official spec page before citing.
- Whether Switch 2's handheld mode applies further clock profiles (as Switch 1's 384 MHz mode did) is not something I found public documentation for.
- Switch 2 running Switch 1 software (compatibility layer) performance characteristics: not researched.

---

## 2. What actually costs time for a low-res target plus full-screen pass

### Takeaway
For this design the cost is almost entirely (fragments shaded) x (work per fragment), so pass resolution is the dominant lever: 480x270 is 7.1x cheaper than 720p and 16x cheaper than 1080p for identical shader code. Vendor material I could reach confirms that full-screen passes sampling a previous pass are a normal pattern and that shader cost only matters in proportion to pixels covered; I did not find a sourced, quantified rule for dependent texture reads or dynamic loop bounds on Maxwell-class hardware, so those must be measured.

### Cited Findings
- Arm (Mali tooling guidance): optimise where the pixels are; a 12-cycle shader that only covers 4 pixels is not worth optimising. Cost is cycles per fragment times fragments covered. **[Med, from search summary of Arm community posts]** — [Arm Community: Mali Graphics Debugger fragment performance](https://community.arm.com/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/new-mali-graphics-debugger-v1-2-features-improve-fragment-performance)
- Arm: a full-screen pass that reads the previous pass's output as a texture is a common pattern; since Mali-G77 (Valhall) texture sampling is about twice as fast as tile-memory (framebuffer fetch/subpass input) access, so replacing texture reads with tile reads gives no direct gain unless you are bandwidth-limited or thrashing the texture cache. **[Med]** — [Arm: Vulkan subpasses, the good, the bad and the ugly](https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/vulkan-subpasses-the-good-the-bad-and-the-ugly)
- Arm's framebuffer guidance (tile-based GPUs): how render targets are started and ended (clear/load, store/discard) determines whether the tile GPU has to read back or write out whole targets; mishandled render-target switches are a classic bandwidth waste. **[Med, title and series known, body not re-read in this session]** — [Arm: Mali Performance 2, How to Correctly Handle Framebuffers](https://community.arm.com/developer/tools-software/graphics/b/blog/posts/mali-performance-2-how-to-correctly-handle-framebuffers)
- Arm publishes a consolidated "GPU Best Practices Developer Guide" and a Vulkanised 2025 talk on mobile best practices (Pete Harris); these are the primary references for tile-based fill-rate guidance. **[High that they exist; contents not extracted]** — [Arm blog announcing the guide](https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/new-developer-guide-arm-mali-application-developer-best-practices); [Vulkanised 2025 slides (PDF)](https://www.vulkan.org/user/pages/09.events/vulkanised-2025/T18-Pete-Harris-Arm-MobileBestPractices.pdf)
- Switch 1's GPU is a desktop-derived Maxwell design (same architecture family as GM107/GTX 750 Ti and GTX 980 Ti), not a PowerVR/Mali-style tile-based deferred renderer, and its cache sizes are small (256 KB L2, >400 ns to main memory). **[High]** — [Chips and Cheese](https://chipsandcheese.com/p/nintendo-switchs-igpu-maxwell-nerfed-edition)
- Real-world resolution sensitivity on Switch 1: in a 2D Godot 3.5 game on Switch homebrew, dropping base resolution from 1920x1080 to 1280x720 was the largest single gain (+7 to 10 fps from about 10 fps), even though the author judged the game mostly CPU-limited. **[Med: homebrew toolchain and open-source GPU driver stack, not the official SDK; anecdotal]** — [Wololo.net, 21 Jan 2026](https://wololo.net/2026/01/21/optimizing-a-2d-godot-game-for-the-nintendo-switch-my-first-hand-experience/)
- Porting-house advice: plan two quality levels on Switch 1, 720p portable and 1080p docked, and treat shader optimisation as a primary GPU concern. **[Low to Med, vendor blog]** — [Pingle Studio](https://pinglestudio.com/blog/porting/what-you-need-to-know-about-nintendo-switch-porting)

### Inferences
Ranked by how badly each cost scales for this specific design (my reasoning from the arithmetic and the findings above; verify by measurement):

1. **Lighting-pass resolution (scales worst).** Linear in fragments: 7.1x at 720p, 16x at 1080p, 64x at 4K. Anything that accidentally moves the light loop to output resolution (for example applying the custom render state on the final upscale draw instead of on a 480x270 intermediate) multiplies cost by 7 to 64. This is the main risk to guard with a test.
2. **Light count inside the loop.** Linear in lights and multiplied by every fragment: 32 lights is 32x the per-fragment work of 1. Unlike sprite lights, a per-pixel loop pays for every light at every pixel regardless of radius. This is the second-worst scaler and the reason "hundreds of bullet lights" cannot go through this loop.
3. **Dynamic loop bound and early-out branches.** On a desktop-derived GPU like Maxwell a uniform-bounded loop is fine: all fragments take the same trip count, so there is no divergence. Per-fragment data-dependent branches (for example `if (dist > radius) continue;`) help only when coherent across neighbouring pixels; on SIMD-style execution, divergent lanes still occupy the warp. Prefer a uniform light count plus branch-free math (`max(0, ...)`, `step`) and measure both forms. I have no vendor citation that quantifies this on Maxwell.
4. **Dependent texture reads.** Two chained lookups per fragment = 259,200 fetches per frame at 480x270, trivial as a count. The risk is cache behaviour rather than count: the second fetch address is not known until the first returns, so it cannot be prefetched, and a 512x512 table at 4 bytes/texel (1 MB) exceeds the Switch 1 GPU's 256 KB L2. If the first lookup is indexed by something spatially coherent (palette index of neighbouring pixels in pixel art is highly repetitive), misses will be rare. Cheap mitigations: single-channel (R8) format for the table (262 KB), nearest filtering, no mipmaps. The historical "dependent texture reads are expensive" rule came from OpenGL ES 2-era PowerVR hardware; I did not locate a current source for it, so it is not cited.
5. **Upscale blit.** One texture fetch per output pixel: 0.92 M (720p), 2.07 M (1080p), 8.3 M (4K) fragments. This is more fragments than the lighting pass, but at about 1 fetch and no math each; it is pure fill-rate and bandwidth. At 4K on Switch 2 docked it writes about 33 MB per frame (RGBA8), about 2 GB/s at 60 fps against 102 GB/s. Not a concern, but it is the part that grows with console output resolution, so measure it as its own pass.
6. **Render-target switches.** The design has two (world to 480x270 target, then to backbuffer). On an immediate-mode-style GPU (Maxwell) a switch is cheap; on tile-based GPUs (most Android phones, Apple, Raspberry Pi's VideoCore) each switch forces a tile flush, and load/store behaviour matters. Two per frame is fine everywhere; the thing to avoid is ping-ponging targets per light or per sprite batch. Note that SDL's 2D renderer decides load/store ops internally; I did not verify what it does on target change.
7. **Ordered dither threshold per light.** A 4x4 or 8x8 Bayer threshold is either a tiny texture fetch or a few integer ops from `gl_FragCoord`; computing the threshold once per fragment outside the loop and reusing it for all lights removes it from the per-light cost.

### Gaps
- I did not find a citable, current vendor statement that quantifies dependent texture read cost, or the cost of dynamically bounded loops, on Maxwell, Ampere, Mali, or Adreno. The Arm best-practices guide and the Qualcomm Adreno and Imagination PowerVR guides were not opened; a follow-up pass should extract their specific wording.
- No public Nvidia document describes Tegra X1 fragment-shader performance characteristics at Switch clocks.
- Whether the SDL 2D "gpu" renderer inserts any extra full-screen copies (for example for logical presentation or when changing render targets) was not verified; inspect a frame in RenderDoc to count passes.

---

## 3. Per-pixel light loop versus accumulating light sprites into a light buffer; tiled/clustered 2D lighting

### Takeaway
A per-pixel loop costs pixels x lights no matter how small the lights are; additive light sprites into a light buffer cost only the summed area the lights cover, and the buffer can be much lower resolution than the game. For small lights (bullets) sprite accumulation wins by one to two orders of magnitude; the uniform loop is competitive only for a small number of large, screen-filling lights. I found one good practitioner source for the light-buffer approach and no sourced crossover numbers, so the crossover below is arithmetic, not a citation.

### Cited Findings
- Alexander Birke (Out Of Bounds Games), 13 Oct 2016, Unity: lights are "stamped" as a single procedural mesh into a light-buffer RenderTexture rendered by a camera matching the main one; lit sprites sample the buffer using viewport position as UV; all lights render in one draw call; off-screen lights are frustum-culled before vertices are generated. **[High]** — [Game Developer: A high performance lighting system for 2D games](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Same source: the light buffer could be reduced to about 10% of the game's resolution "without having any artifacts" (bilinear upsampling hides it), which cuts fill-rate cost; the shipped game had about 30 laser lights on screen and the technique is described as supporting hundreds; it ran at "very respectable frame rates" on PlayStation Vita. No frame-time numbers are given. **[High for what the article says; performance claim is qualitative]** — [Game Developer](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Same source, limitations: no shadows (adding them would likely rule out the low-resolution buffer) and no specular. **[High]** — [Game Developer](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Older forum practice: draw multiple non-overlapping lights into each light buffer to cut texture binds and fill rate. **[Low, forum]** — [JVM Gaming thread](https://jvm-gaming.org/t/2d-lighting-tribulations-with-shaders/37145)
- Unity's 2D renderer moved toward pre-rendered light buffers with adjustable/dynamic resolution, reporting a slight fps gain on low-end Android phones. **[Med, PR description via search summary]** — [Unity Graphics PR #1798](https://github.com/Unity-Technologies/Graphics/pull/1798)
- Godot 2 era: a handful of 2D lights (about five) measurably hurt frame rate even with a tiny shadow buffer, because each light re-drew lit geometry. **[Low: 2016 issue, engine since rewritten]** — [Godot issue #4151](https://github.com/godotengine/godot/issues/4151)

### Inferences
- **Cost model.** Loop: `W x H x N` light evaluations. Sprites: `sum of pi x r_i^2` fragment writes (clipped to screen) with additive blending, each a cheap falloff computation or a single fetch from a falloff texture. At 480x270:
  - 32 lights in the loop: 4.15 M evaluations per frame, fixed.
  - 32 sprite lights of radius 24 px: 32 x 1,810 = about 58,000 fragments (72x fewer).
  - 300 bullet lights of radius 8 px: 300 x 201 = about 60,000 fragments. The same 300 lights in a loop would be 38.9 M evaluations (about 650x more).
  - 4 large lights of radius 150 px: about 4 x 70,700 clipped to roughly 4 x 60,000 = 240,000 fragments versus 518,400 loop evaluations: still cheaper as sprites, but now within 2x, and sprites add blending bandwidth and a render-target pass.
- **Crossover rule of thumb (derived, unsourced):** the loop only wins when average light coverage approaches the whole screen, i.e. `mean light area >= screen area`, which in practice means a few ambient/global lights. For everything radius-limited, sprites win at every count. A sensible hybrid is: a small fixed loop (for example 4 to 8) for large "hero" lights that need exact per-pixel dither behaviour, and an accumulated light buffer for the many small ones.
- **Dither with a light buffer.** The ordered-dither threshold can be applied once when the light buffer is combined with the scene (quantising accumulated intensity) instead of per light; this changes the look slightly (dithering the sum rather than each light) and should be compared visually. With a 480x270 scene the light buffer can simply be 480x270 (or 240x135 with nearest sampling for a deliberately chunky look); the 10% figure from the Birke article applies to HD-resolution games and is not needed here.
- **Blending cost on mobile.** Additive sprites are overdraw: hundreds of overlapping large lights would recreate the fill-rate problem. Small bullet lights do not. An R8 or RG8/R11G11B10 light buffer keeps blend bandwidth low.
- **Tiled/clustered 2D.** For hundreds of lights that must stay in a per-pixel loop (for per-light dither or palette-ramp logic), bin lights into a coarse screen grid on the CPU (for example 16x16-px tiles: 30x17 = 510 tiles at 480x270), upload a small index texture or buffer, and loop only over the lights in the fragment's tile. Per-fragment cost becomes proportional to local light density rather than total count. This adds a dependent read per light and CPU binning per frame; with bullets it is simpler and cheaper to use sprites. I did not find a 2D-specific sourced write-up of this in the calls available; it is the standard Forward+/clustered idea reduced to 2D.

### Gaps
- No sourced benchmark comparing loop versus light-sprite accumulation on Tegra X1 or any mobile GPU was found. The crossover has to be measured with the stress scene in section 7.
- No source located for tiled/clustered lighting specifically in 2D pixel-art games.
- The Birke article gives no frame times and targeted Vita/PC, not Switch.

---

## 4. SDL3 on Switch and Switch 2: what is publicly stated

### Takeaway
Confirmed: an SDL3 port for both Switch and Switch 2 exists in a separate, zlib-licensed repository available only to developers under Nintendo NDA (contact Ryan Gordon), commercial games ship on it, and the SDL wiki's GPU page lists "Nintendo Switch" among the platforms supported by SDL_GPU's Vulkan backend. Not public: whether SDL_GPU and the 2D "gpu" renderer (and SDL_CreateGPURenderState) work on Switch 2, which graphics API the Switch 2 port uses, whether NVN is involved anywhere, and any performance characteristics.

### Cited Findings

Confirmed public statements
- SDL wiki README-switch: SDL3 runs on Nintendo Switch; "both Switch and Switch 2 are supported"; "There are commercial games shipping with this port"; the port lives in a separate repository, is free under the zlib license, and is available only to those under the appropriate NDAs with Nintendo; contact Ryan (icculus at icculus dot org). The page says nothing about a GPU API, Vulkan, or NVN. **[High]** — [SDL wiki: README-switch](https://wiki.libsdl.org/SDL3/README-switch); the same file ships in the 3.4 source tree, e.g. [Debian's copy for 3.4.2](https://sources.debian.org/src/libsdl3/3.4.2%2Bds-1/docs/README-switch.md)
- SDL wiki CategoryGPU, Vulkan backend: "Supported on Windows, Linux, Nintendo Switch, and certain Android devices." D3D12: Windows 10+, Xbox One and Series X|S via GDK. Metal: macOS 10.14+, iOS/tvOS 13+. The page does not mention Switch 2, NVN, or PlayStation. **[High]** — [SDL wiki: CategoryGPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Same page: the Vulkan backend requires Vulkan 1.0 plus listed extensions/features (including `VK_KHR_swapchain`, `independentBlend`, `imageCubeArray`); "Each backend (Vulkan, Metal, D3D12) requires a different shader format"; SDL_shadercross cross-compiles HLSL or SPIR-V to SPIR-V, DXBC, DXIL, or MSL, with offline ahead-of-time compilation preferred. **[High]** — [SDL wiki: CategoryGPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Same page, performance FAQ: the GPU API is "a relatively thin layer over the underlying graphics API"; RenderDoc is the recommended tool for diagnosing performance issues. **[High]** — [SDL wiki: CategoryGPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Ryan Gordon, 2018 (SDL2 era): reported SDL's Vulkan support working on the original Switch. **[Med, from search summary of a Patreon post]** — [Patreon: SDL2 Switch](https://www.patreon.com/posts/sdl2-switch-17018548)
- SIGGRAPH 2025 SDL panel: Sanjay Madhav said PS4/PS5 and Switch ports exist but "you need like the NDA", while the Xbox code is open source; Evan Hemsley (SDL GPU lead) named Nintendo, PS5 and Xbox as targets for write-once deployment and mentioned Switch's unified memory architecture in passing. The panel did not mention NVN, Switch 2, or which API SDL_GPU uses on Nintendo hardware. **[High for what was said]** — [SDL wiki: SIGGRAPH 2025 panel transcript](https://wiki.libsdl.org/SDL3/SIGGRAPH2025PanelTranscript)
- SDL supported-platforms page lists Switch as a separate, NDA-only port. **[Med, via search summary]** — [SDL wiki: SupportedPlatforms](https://wiki.libsdl.org/SDL3/SupportedPlatforms)
- SDL 3.4.0 added `SDL_CreateGPURenderer()`, `SDL_GetGPURendererDevice()`, and `SDL_CreateGPURenderState()`, `SDL_SetGPURenderStateFragmentUniforms()`, `SDL_SetGPURenderState()`, `SDL_DestroyGPURenderState()` for fragment shaders with the GPU 2D renderer. **[High]** — [SDL WhatsNew.txt at release-3.4.2](https://skia.googlesource.com/external/github.com/libsdl-org/SDL/+/refs/tags/release-3.4.2/WhatsNew.txt); [SDL_CreateGPURenderState](https://wiki.libsdl.org/SDL3/SDL_CreateGPURenderState); [Announcing SDL 3.4.0](https://discourse.libsdl.org/t/announcing-sdl-3-4-0/65438)
- December 2025 commit: "Vulkan windows get the Vulkan GPU backend in the gpu renderer by default". **[Med, commit title only]** — [SDL Discourse commit mirror](https://discourse.libsdl.org/t/sdl-vulkan-windows-get-the-vulkan-gpu-backend-in-the-gpu-renderer-by-default/65023)

### Inferences
- Because the only SDL_GPU backend publicly listed for Nintendo hardware is Vulkan, the shader the Switch build would consume is most likely the same SPIR-V blob the Linux/Windows Vulkan build uses (SDL_GPU's Vulkan backend takes SPIR-V; SDL_shadercross can produce it from HLSL). This is an inference about the NDA port, not a confirmed statement; keep the HLSL source as the single source of truth and build SPIR-V/DXIL/MSL offline so a different console format would be a build-step change.
- "Nintendo Switch" on the CategoryGPU page most naturally reads as Switch 1 (it predates or is not updated for Switch 2). Whether SDL_GPU is functional in the Switch 2 port is unknown from public material.
- Since `SDL_CreateGPURenderState` only works with the "gpu" 2D renderer backend, the design depends on SDL_GPU existing on the console. Keep a no-custom-shader path (section 8) so the game can ship on a platform whose port lacks it, and ask Ryan Gordon this exact question as soon as an NDA is in place: (a) is SDL_GPU supported on Switch and Switch 2 in the port, (b) is the 2D "gpu" renderer with custom render state supported, (c) which shader format.
- The Vulkan-backend requirement of Vulkan 1.0 plus common features is low enough that a Maxwell-class GPU meets it; the constraint is the platform's driver/SDK, which is NDA territory.

### Gaps
- **Not public:** which graphics API the SDL Switch 2 port uses; whether Nintendo's Vulkan implementation on Switch 2 is offered to developers; anything about NVN/NVN2 use inside SDL. I found no SDL maintainer statement on NVN at all. Do not assume either way.
- **Not public:** whether the 2D "gpu" renderer backend and `SDL_CreateGPURenderState` are available/enabled in the NDA Switch repository, and whether SDL_shadercross has a console output target.
- I did not search SDL GitHub issues/discussions exhaustively (two targeted searches returned no relevant threads). A direct search of `libsdl-org/SDL` issues for "Switch" plus "GPU" is a worthwhile follow-up.
- SDL 3.2 release notes were not checked for console statements.
- A naming discrepancy surfaced: one Debian experimental manpage lists `SDL_SetRenderGPUState` while the wiki and 3.4 notes say `SDL_SetGPURenderState`. Check the header in the SDL version actually in use. — [Debian manpage](https://dyn.manpages.debian.org/experimental/libsdl3-doc/SDL_SetRenderGPUState.3); [SDL wiki](https://wiki.libsdl.org/SDL3/SDL_SetGPURenderState)

---

## 5. Postmortems and reports of 2D games on Switch

### Takeaway
I found very little public, technical, GPU-specific postmortem material for 2D indie games on Switch within this session; the best-documented case (Dead Cells) is press coverage of a performance problem and its fix timeline, not an engineering write-up. What evidence exists points to CPU and output resolution being the usual Switch 1 bottlenecks for 2D games, more often than shader cost.

### Cited Findings
- Dead Cells: launched on Switch August 2018 with frame-rate drops (a reviewer estimated around 40 fps in busy areas); Motion Twin apologised; a September 2018 patch added a 30 fps option as a stopgap; the February 2019 "Pimp My Run" update (v1.1) delivered a 60 fps mode described as stable / very close to 60. No technical cause is given in the coverage I found. **[Med, press coverage]** — [Nintendo Life, Aug 2018](https://www.nintendolife.com/news/2018/08/motion_twin_apologises_for_frame_rate_drops_in_switch_version_of_dead_cells); [Nintendo Life, Sep 2018](https://www.nintendolife.com/news/2018/09/motion_twins_band-aid_patch_for_dead_cells_on_switch_adds_30fps_option); [Nintendo Life, Feb 2019](https://www.nintendolife.com/news/2019/02/dead_cells_switch_update_adds_60fps_and_custom_game_support); [Game Informer](https://gameinformer.com/2019/02/14/big-dead-cells-update-and-switch-performance-fix-is-out-now); [Kotaku](https://kotaku.com/dead-cells-developers-say-improving-switch-performance-1828194147)
- 2D Godot 3.5 card game on Switch homebrew (Jan 2026): about 10 fps before optimisation, 20 to 25 fps after; author concluded it was "limited more by the CPU than the GPU" (per-frame script work, node counts, GUI updates); biggest single gain was 1080p to 720p base resolution (+7 to 10 fps); texture compression had no noticeable frame-rate effect; the PC profiler did not reveal the Switch-specific bottlenecks. **[Med: homebrew stack, not the official SDK; scripting-heavy engine]** — [Wololo.net](https://wololo.net/2026/01/21/optimizing-a-2d-godot-game-for-the-nintendo-switch-my-first-hand-experience/)
- Japanese engineers on Switch 1 development: CPU and RAM were the limiting resources ("main processing would take up its full capacity, making it difficult to deal with background loading"). **[Med]** — [Automaton](https://automaton-media.com/en/game-development/the-nintendo-switch-limited-cpu-and-ram-but-it-also-made-optimization-a-fun-puzzle-to-figure-out-japanese-engineers-talk-about-difficulties-they-faced/)
- Noita: I found no statement from Nolla Games on why there was no Switch version; the commonly repeated explanation (per-pixel world simulation is CPU-heavy and Switch 1's CPU is weak) comes from third-party articles and is speculative. **[Low]** — [Attack of the Fanboy](https://attackofthefanboy.com/guides/is-noita-coming-to-nintendo-switch/); [Gamepressure, Apr 2024](https://gamepressure.com/newsroom/noita-console-xbox-ps4-ps5-switch-release/z36bef)
- General coverage of the difficulty of Switch ports (NPR, Nov 2020) exists but is not technical. **[Low relevance]** — [NPR](https://www.npr.org/2020/11/19/936398340/its-not-easy-porting-games-to-the-nintendo-switch-but-developers-do-it-anyhow)

### Inferences
- For a C++ game with a 120 Hz fixed timestep, the Switch 1 CPU deserves as much attention as the shader: the docked/handheld CPU clock on Switch 1 is about 1 GHz on four Cortex-A57 cores (background knowledge; the 2016 DF report covers it), and at 120 Hz the simulation has 8.3 ms per step; if a rendered frame ever needs two or three sim steps to catch up, CPU time is what breaks 60 fps. Budget CPU and GPU separately (section 7).
- The Dead Cells arc (ship, drop frames, add 30 fps option, fix later) is the cautionary pattern: a locked-60 action game needs its worst-case scenes measured before submission, not average scenes.
- The Godot report that the PC profiler did not predict Switch bottlenecks supports testing on a slow proxy device instead of extrapolating from a fast PC.

### Gaps
- No technical postmortems located (in the calls available) for Hollow Knight, Enter the Gungeon, Core Keeper, Sea of Stars, Animal Well, Eastward, or Children of Morta on Switch, and nothing on MonoGame/FNA, GameMaker, or Unity 2D-light costs specifically on Switch. One broad search for "2D lighting Switch fill rate postmortem" returned nothing Switch-specific. These remain open; targeted per-title searches (and GDC Vault, BlitWorks/Sickhead/Abstraction blogs) are the follow-up.
- No source found explaining what Motion Twin actually changed to reach 60 fps in Dead Cells.
- Noita's current Switch status as of November 2026 was not verified.

---

## 6. Proxy hardware for testing without a devkit

### Takeaway
The best-evidenced PC-side proxy for Switch 1's GPU at its docked clock is an Intel HD 530-class integrated GPU (Skylake GT2), per a direct low-level comparison; Switch 1 handheld runs the GPU at 40% of the docked clock, so "must hold 60 fps on HD 530-class graphics with about 2.5x headroom on GPU time" is a defensible planning rule. An Nvidia Shield TV has the same SoC but runs the GPU at about 1 GHz, so it over-performs handheld Switch by roughly 3x in clock terms. No proxy reproduces Nintendo's driver, OS, or thermal behaviour.

### Cited Findings
- Switch 1's iGPU "performs comparably to an Intel HD 530 in many tests" at 768 MHz; the HD 530 leads where memory bandwidth matters (128-bit DDR4-2133 versus 64-bit LPDDR4). **[High]** — [Chips and Cheese](https://chipsandcheese.com/p/nintendo-switchs-igpu-maxwell-nerfed-edition)
- Shield Android TV uses the same Tegra X1 with the GPU at about 1 GHz versus Switch's 768 MHz docked and 307.2 MHz handheld. **[Med]** — [Wccftech](https://wccftech.com/nintendo-switch-tegra-x1-run-full-potential-gpu-downclocked-portable-mode-preserve-battery-life/); [GamesRadar](https://www.gamesradar.com/report-says-the-nintendo-switch-runs-slower-than-we-thought-but-its-not-all-bad-news)
- Overclocking a Switch's Tegra X1 yields clearly better performance, showing that retail clocks, not the silicon, set the performance level. **[Med]** — [Notebookcheck](https://www.notebookcheck.net/Overclocked-Nintendo-Switch-performs-reasonably-better-than-stock-in-new-emulation-and-benchmark-tests.910088.0.html)
- Switch homebrew runs Godot 3.5 games on retail hardware (an unofficial route to real-hardware numbers, with a different software stack). **[Med]** — [Wololo.net](https://wololo.net/2026/01/21/optimizing-a-2d-godot-game-for-the-nintendo-switch-my-first-hand-experience/)
- SDL_GPU's Vulkan backend needs Vulkan 1.0 plus features including `independentBlend` and `imageCubeArray`, with some requirements relaxable on Android via device-creation properties; any proxy must meet these to run the "gpu" renderer at all. **[High]** — [SDL wiki: CategoryGPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Virtuos (porting studio) has said Switch 2's GPU capability is comparable to Xbox Series S for porting purposes (with CPU weaker). **[Low to Med, press paraphrase of a studio opinion]** — [TechRadar](https://www.techradar.com/gaming/virtuos-believes-the-gpu-capabilities-of-the-nintendo-switch-2-and-xbox-series-s-are-comparable-making-it-easier-to-port-some-games-that-run-at-60fps-to-the-new-console)

### Inferences
Proxy ranking for Switch 1 (reliability is my judgment; clock ratios are arithmetic on cited clocks):

| Proxy | Relation to Switch 1 | Reliability | Notes |
|---|---|---|---|
| Intel HD 530 / HD 620 / UHD 620 laptop or mini-PC (Vulkan on Linux via Mesa ANV, or Windows D3D12) | About equal to docked GPU per Chips and Cheese; about 2.5x faster than handheld (768/307.2) | Good for GPU shader throughput order of magnitude; CPU is far faster than Switch's | Cheap, common, runs the real SDL_GPU Vulkan/D3D12 path and RenderDoc. Best first proxy. Rule: lighting GPU time measured here x 2.5 approximates handheld. |
| Intel HD 4000 / HD 4400 (Ivy Bridge/Haswell) | Slower than HD 530; plausibly nearer to handheld | Medium to poor | Vulkan support on these generations is incomplete on Linux and absent on Windows, and they lack D3D12 feature level/binding tier certainty; may not run SDL_GPU at all. Verify before buying. Unsourced. |
| Nvidia Shield TV (2015/2017/2019) | Same SoC family, GPU at about 1 GHz = 1.3x docked, 3.3x handheld by clock | Good architecture match, wrong clock, Android OS and driver | Needs an Android build of the game with SDL_GPU Vulkan; same GPU architecture means branch/loop/texture-cache behaviour is representative. Divide headroom by about 3.3 for handheld. |
| Jetson Nano (Tegra X1 derivative) | Same Maxwell architecture; reportedly half the GPU lanes (128) | Potentially the closest to handheld in raw throughput | Linux with Nvidia's Vulkan driver, so the desktop SDL_GPU Vulkan path should run. I did not source its specs in this session; verify core count, clocks, and Vulkan version before relying on it. |
| Steam Deck with TDP and GPU clock limits | Much faster GPU (RDNA 2), different architecture | Poor as a Switch 1 proxy; reasonable as a pessimistic Switch 2 handheld stand-in and as a low-power target in its own right | Useful mainly because gamescope/MangoHud give easy frame-time logging and clock caps let you sweep "how much GPU does this need". |
| Raspberry Pi 4 (VideoCore VI, V3DV Vulkan) / Pi 5 (VideoCore VII) | Tile-based, much weaker than Tegra X1 (Pi 4) | Poor as a predictor, good as a floor | If it holds 60 fps on a Pi 4 at 480x270 it will hold on Switch; failure there proves little. Also exercises tile-based behaviour (render-target switches). Unsourced; verify V3DV meets SDL_GPU's feature list. |
| Retail Switch via homebrew | Real hardware, real clocks | Hardware exact; software stack (open-source drivers, no official SDK) differs; not usable for shipping; outside Nintendo's terms | Mentioned only because public reports use it; an official devkit after approval replaces it. |

- For Switch 2, any PC with a discrete GPU at or above GTX 1650 / RTX 2050-mobile class, or a Steam Deck, is a conservative stand-in for this workload; the design's cost on Switch 2 is dominated by the final blit resolution, which is trivial.
- CPU proxying is separate: none of the x86 proxies approximate Switch 1's four 1 GHz Cortex-A57 cores. A Raspberry Pi 4 (Cortex-A72 at 1.5 to 1.8 GHz) or Jetson Nano (Cortex-A57) is the closer CPU proxy; alternatively cap a PC core with a frequency governor and apply a safety factor. Unsourced.

### Gaps
- Jetson Nano / Jetson TX1 GPU specifications, clocks, Vulkan driver version: not sourced in this session (search returned nothing on Jetson).
- No source found benchmarking any of these proxies against a retail Switch on a fragment-bound 2D workload; the HD 530 comparison is compute-benchmark based (Vulkan/OpenCL microbenchmarks), not a rendering fill-rate test.
- Whether Mesa V3DV (Raspberry Pi) and older Intel generations satisfy SDL_GPU's Vulkan feature requirements was not checked.
- Steam Deck versus Switch 2 relative GPU performance: not sourced here.

---

## 7. Benchmarking method and performance budget

### Takeaway
SDL_GPU's public documentation exposes no GPU timestamp/query API and points to RenderDoc for performance diagnosis, so per-pass GPU time has to come from external tools (RenderDoc, vendor profilers, Tracy only if you own the Vulkan handles) or from differential measurement (toggle the pass, sweep the light count, and compare frame times with vsync off). Underlying mechanism on Vulkan is timestamp queries (`vkCmdWriteTimestamp`, scaled by `timestampPeriod`), which is what those tools use.

### Cited Findings
- SDL's GPU documentation contains no timing or query section; debugging/performance guidance is RenderDoc on Windows/Linux, Xcode for Metal, and validation layers. `SDL_QueryGPUFence` / fences only report when a submitted command buffer has finished. **[High for the wiki page; absence of a feature is inferred from the docs]** — [SDL wiki: CategoryGPU](https://wiki.libsdl.org/SDL3/CategoryGPU)
- Vulkan timestamp queries: supported when the device's `timestampPeriod` limit is non-zero (also check `timestampComputeAndGraphics`); write timestamps into a query pool inside the command buffer before and after the work (`vkCmdResetQueryPool`, then `vkCmdWriteTimestamp`), read back later, subtract, mask with `timestampValidBitMask`, multiply by `timestampPeriod` to get nanoseconds. Khronos notes this gives "proper approximate timing results on most GPUs". **[High]** — [Khronos Vulkan sample: Timestamp queries](https://docs.vulkan.org/samples/latest/samples/api/timestamp_queries/README.html); [Vulkan Guide: profiling](https://docs.vulkan.org/guide/latest/profiling.html); [vkCmdWriteTimestamp reference](https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/vkCmdWriteTimestamp.html)
- `VK_EXT_calibrated_timestamps` lets GPU timestamps be mapped into the CPU time domain. **[High]** — [Vulkan docs: VK_EXT_calibrated_timestamps](https://docs.vulkan.org/features/latest/features/proposals/VK_EXT_calibrated_timestamps.html)
- Tracy's Vulkan GPU zones (`TracyVkZone(ctx, cmdbuf, name)`) are built on Vulkan timestamp queries, need a Tracy Vulkan context plus a dedicated command buffer for calibration, use `VK_EXT_calibrated_timestamps` when available to align with CPU zones, and expect every profiled command buffer to actually be submitted. **[Med, from search summaries of the Tracy manual and downstream users]** — [Vulkan-ValidationLayers profiling notes](https://fuchsia.googlesource.com/third_party/Vulkan-ValidationLayers/+/refs/heads/main/layers/profiling/profiling.md); [Tracy integration, Vulkan 3D Graphics Rendering Cookbook](https://www.packtpub.com/en-EE/product/vulkan-3d-graphics-rendering-cookbook-9781803248110/chapter/adding-user-interaction-and-productivity-tools-4/section/integrating-tracy-into-c-applications-ch04lvl1sec31)
- Direct3D 12 has the equivalent mechanism (timestamp queries with a per-command-queue timestamp frequency). **[High]** — [Microsoft Learn: Timing (Direct3D 12)](https://learn.microsoft.com/en-us/windows/win32/direct3d12/timing)
- Arm's tools (Streamline overdraw map, Mali Graphics Debugger fragment-cost view, Mali Offline Compiler cycle counts) give per-shader static cost and overdraw views on Mali devices. **[Med]** — [Arm Community: fragment performance in Mali Graphics Debugger](https://community.arm.com/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/new-mali-graphics-debugger-v1-2-features-improve-fragment-performance); [Arm forum: Mali Offline Compiler arithmetic vs texture cycles](https://community.arm.com/support-forums/f/mobile-graphics-and-gaming-forum/54081/mali-offline-compiler---arithmetics-cycles-vs-texture-cycles)
- A PC profiler can fail to show console-specific bottlenecks (Godot/Switch homebrew report). **[Med]** — [Wololo.net](https://wololo.net/2026/01/21/optimizing-a-2d-godot-game-for-the-nintendo-switch-my-first-hand-experience/)

### Inferences (recommended method; my synthesis)

Measuring GPU time per pass with SDL_GPU
1. **RenderDoc** (confirmed as SDL's recommended tool): capture a frame on the proxy, read per-event durations in the Performance Counter Viewer / event timings for the lighting draw and the upscale draw. Single-frame, noisy on integrated GPUs; take several captures. Also use it once to verify pass count and that the lighting draw really covers 129,600 pixels.
2. **Differential timing (no API needed, works everywhere including a future devkit).** Run with vsync off and frame pacing uncapped; record frame time for: (a) full frame, (b) lighting shader replaced by passthrough, (c) lights = 0, 8, 16, 32, (d) pass at 480x270 versus forced 960x540 and 1280x720. Lighting cost = (a) minus (b); the slope of (c) gives ms per light; (d) confirms linear scaling with fragments and yields ns per fragment-light. On a GPU-bound scene this is reliable; if the frame is CPU-bound the differences vanish, so first confirm GPU-bound by checking that frame time moves when resolution changes.
3. **Coarse in-engine GPU timing via fences:** submit with `SDL_SubmitGPUCommandBufferAndAcquireFence`, wait on the fence, and time submit-to-complete with `SDL_GetPerformanceCounter`. This measures whole-command-buffer latency including queueing, not pure shader time; adequate for regression tracking in a benchmark mode, not for absolute numbers. (API names from the SDL_GPU function list; behaviour inferred.)
4. **Tracy GPU zones / raw timestamp queries** require the `VkDevice` and `VkCommandBuffer`, which SDL_GPU does not hand out through its public API as far as I know (unverified against 3.4 headers; check for property getters before ruling it out). Use Tracy for CPU zones regardless: fixed-step update, render build, submit, present.
5. **Vendor/OS tools on proxies:** MangoHud or gamescope frame-time logging on Linux/Steam Deck, Intel GPA or PresentMon on Windows/Intel iGPUs, Nvidia Nsight on Nvidia hardware, Android GPU Inspector / vendor profilers on a Shield. (Not individually sourced in this session.)

Stress scene (repeatable)
- Deterministic: fixed RNG seed, fixed camera, scripted spawner, no input; launched by a command-line flag; fixed duration (for example 10 s warm-up discarded, then 60 s recorded).
- Worst-case content: 32 lights active with maximum radii so every fragment is inside many lights (defeats any early-out), lights moving so uniforms update every frame, the maximum sprite/bullet count the design allows, plus the screen-shake/flash effects that coincide with peak action.
- Matrix: light count {0, 8, 16, 32} x pass resolution {480x270, plus 2x and 720p as scaling checks} x output {1280x720, 1920x1080, 3840x2160 where available} x vsync {off for cost measurement, on for delivered-frame validation}.
- Record per run: mean, median, 99th and 99.9th percentile frame time, maximum, count of frames over 16.67 ms; CPU time split (sim step time x steps per frame, render-build time, submit/present time); GPU model, driver, power state (plugged/battery, TDP cap). Write CSV so runs can be diffed in CI or by hand.
- Run on wall power and on battery for laptops/handhelds; let the device heat-soak for a few minutes to catch throttling.

Expressing a budget (proposal, to be confirmed by measurement)
- Frame: 16.67 ms at 60 fps. Reserve about 20% (3.3 ms) as headroom for OS/driver variance and thermal state; plan to about 13 ms.
- GPU on Switch 1 handheld target: lighting pass <= 2.0 ms, upscale blit <= 1.0 ms, sprite/tile rendering into the 480x270 target <= 2.0 ms; total GPU <= 5 ms so the GPU is never the limiter.
- Translate to the proxy: on an HD 530-class GPU (about docked-Switch level, about 2.5x handheld by clock ratio), require lighting <= 0.8 ms and whole-frame GPU <= 2 ms in the worst-case stress scene. On a Shield TV (about 3.3x handheld), require lighting <= 0.6 ms. These factors come from the 768/307.2 and 1000/307.2 clock ratios and assume linear scaling.
- CPU: the 120 Hz sim means two steps per 60 fps frame in steady state; budget each step <= 2.5 ms on the target (so 5 ms per frame, leaving room for a third catch-up step without missing vsync), render build and submit <= 3 ms. On a desktop CPU several times faster per core than a 1 GHz Cortex-A57, hold each step to well under 0.5 ms.
- Express the lighting budget as a derived constant too: ns per fragment-light = lighting ms / (129,600 x active lights). Tracking that number across commits catches shader regressions independent of scene.
- Pass/fail gate for the stress scene: 99.9th-percentile frame time under 16.67 ms with vsync on, zero dropped frames over 60 s, on the slowest proxy.

### Gaps
- Whether SDL 3.4 exposes underlying Vulkan handles from an `SDL_GPUDevice` (which would enable Tracy GPU zones or hand-written timestamp queries) was not verified; searches for SDL_GPU timestamp-query support in SDL's issue tracker returned nothing relevant.
- MangoHud/gamescope logging formats and their 1%-low definitions, Intel GPA, Nsight, and RenderDoc's counter documentation were not opened; tool recommendations above are from general knowledge and should be checked against current docs.
- No published budget breakdowns (ms per pass) for shipped 2D Switch games were found to calibrate the proposed numbers against.
- What profiling tools the Nintendo SDKs provide is NDA-covered and not public.

---

## 8. Fallbacks commonly used

### Takeaway
The standard levers are, in order of payoff for this design: keep (or lower) the lighting resolution, replace per-pixel loop lights with accumulated light sprites for small lights, cap and prioritise the loop's light count, and keep a no-shader path. Sourced examples exist for reduced-resolution light buffers and for user-facing frame-rate options; the rest is common practice that I could not tie to a specific citation in this session.

### Cited Findings
- Reduced-resolution light buffer: down to about 10% of game resolution without visible artifacts for soft lights with bilinear upsampling; incompatible with hard shadows. **[High]** — [Game Developer (Birke, 2016)](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Culling lights off-screen before they generate any geometry. **[High]** — [Game Developer (Birke, 2016)](https://www.gamedeveloper.com/design/a-high-performance-lighting-system-for-2d-games)
- Dynamic/adjustable resolution for 2D light and normal buffers in Unity's 2D renderer. **[Med]** — [Unity Graphics PR #1798](https://github.com/Unity-Technologies/Graphics/pull/1798)
- Lowering base render resolution (1080p to 720p) as the single most effective Switch 1 fix in one 2D project. **[Med]** — [Wololo.net](https://wololo.net/2026/01/21/optimizing-a-2d-godot-game-for-the-nintendo-switch-my-first-hand-experience/)
- Shipping a user-selectable 30 fps mode as a stopgap when 60 fps is not held (Dead Cells, Sep 2018), then restoring 60 fps after optimisation (Feb 2019). **[Med]** — [Nintendo Life](https://www.nintendolife.com/news/2018/09/motion_twins_band-aid_patch_for_dead_cells_on_switch_adds_30fps_option); [Nintendo Life](https://www.nintendolife.com/news/2019/02/dead_cells_switch_update_adds_60fps_and_custom_game_support)
- Separate handheld and docked quality levels on Switch 1 are standard porting advice. **[Low to Med]** — [Pingle Studio](https://pinglestudio.com/blog/porting/what-you-need-to-know-about-nintendo-switch-porting)
- SDL's custom render state is optional: passing NULL to `SDL_SetGPURenderState` clears it and returns to the renderer's default shader, and the API exists only on the "gpu" renderer from 3.4.0. **[High]** — [SDL wiki: SDL_SetGPURenderState](https://wiki.libsdl.org/SDL3/SDL_SetGPURenderState); [SDL WhatsNew 3.4](https://skia.googlesource.com/external/github.com/libsdl-org/SDL/+/refs/tags/release-3.4.2/WhatsNew.txt)

### Inferences
Fallback ladder for this design, cheapest to implement first:
1. **Light-count tiers** as a uniform: 32 / 16 / 8 / 0. Because cost is linear in the loop bound, halving the cap halves lighting time. Compile-time `MAX_LIGHTS` variants avoid any dynamic-bound overhead if measurement shows one.
2. **Prioritise before capping.** Each frame, score lights on the CPU by on-screen contribution (intensity x clipped on-screen area, with a bonus for the player's light), drop off-screen lights entirely (bounding circle versus viewport), keep the top N. Add hysteresis or fade-out so lights do not pop when they fall off the list.
3. **Move small lights to a light buffer** (section 3): bullets and pickups become additive sprites; the loop keeps only a few large lights. This is the structural fix if the design wants hundreds of lights.
4. **Half-resolution lighting** (240x135, nearest-sampled) is available but with a 480x270 base it changes the pixel-art look; treat it as a last resort or a stylistic option, not the first lever, since the pass is already at about 1/7 of 720p.
5. **Hoist per-fragment constants** out of the loop (dither threshold, the two dependent lookups) so only distance/falloff/compare remain per light.
6. **No-shader path:** NULL render state plus baked/vertex-colour tinting or a pre-multiplied darkness overlay sprite. Needed anyway for SDL renderer backends other than "gpu" and as insurance if the console port lacks SDL_GPU (section 4). Keep it exercised by a test or a debug toggle so it does not rot.
7. **Auto-select tier at startup** from a 1-second micro-benchmark of the lighting pass (differential timing as in section 7) and expose a manual override; on fixed console hardware, hard-code per-platform and per-mode (handheld/docked) tiers after measuring on the devkit.

### Gaps
- No sourced example found of a shipped 2D game describing light sorting/culling by screen contribution or a light-count cap on Switch specifically.
- No sourced data on visual acceptability of half-resolution lighting in low-resolution pixel-art games.
- Whether SDL's non-"gpu" renderer backends would be the ones available on a given console port is not public.
