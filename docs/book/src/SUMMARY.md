# Summary

[Introduction](introduction.md)
[Creative Vision](creative-vision.md)

---

# For Artists & Musicians

- [Getting Work Into the Game](getting-work-into-the-game.md)
- [Art Specification](art/art-spec.md)
- [Aseprite Setup Guide](art/art-aseprite-guide.md)
- [Character Animation Process](art/character-animation-process.md)
- [Walk Cycle: Blocking Strategy](art/walk-cycle-blocking.md)
- [First Character: A Walkthrough](art/first-character-walkthrough.md)
- [Action Animation: Stretch and Smears](art/action-animation.md)
- [Art Files and Organization](art/art-organization.md)
- [Color Theory and Palette Design](art/color-theory.md)
- [Tileset Palette Design](art/tileset-palette.md)
- [World and Color Script](art/color-script.md)
- [Planning an Area's Palette](art/area-palettes.md)
- [Character Designs: Knight](art/characters/knight.md)
- [Enemy Archetypes](enemy-archetypes.md)
- [Game Feel — Feedback Anchors](game-feel.md)
- [Pigment — Palette Tool](art/pigment.md)
- [Working with Pigment](art/working-with-pigment.md)
- [The Art Loop: Pigment, Aseprite, the Game](art/art-loop.md)
- [Tools and Generators](tools.md)
- [Art Learning Resources](art/art-resources.md)
- [Audio Specification](audio-spec.md)
- [Music Track List](music-track-list.md)
- [Audio Learning Resources](audio-resources.md)

---

# For Developers

- [Development Environment](guide/environment.md)
- [Building and Running](guide/building.md)
- [Project Tour](guide/project-tour.md)
- [Architecture Overview](architecture/overview.md)
- [Game Loop and Fixed Timestep](architecture/game-loop.md)
- [ECS with EnTT](architecture/ecs.md)
- [Rendering Pipeline](architecture/rendering.md)
- [Input Handling](architecture/input.md)
- [Aiming and Shooting](architecture/shooting.md)
- [Weapons and Pickups](architecture/weapons.md)
- [Melee Attack and Dash](architecture/melee-and-dash.md)
- [Room Progression and Waves](architecture/room-progression.md)
- [Smooth Character Movement](architecture/smooth-movement.md)
- [Sprite Animation](architecture/sprite-animation.md)
- [Tilemaps and LDtk Integration](architecture/tilemaps.md)
- [Scene Management](architecture/scenes.md)
- [Player Classes](architecture/player-classes.md)
- [Art Integration Guide](art/art-integration.md)
- [Audio Integration Guide](audio-integration.md)

---

# Planning

- [Production Plan](production-plan.md)
- [Switch Port Plan](guide/switch-port-plan.md)

---

# Playtesting

- [Playtest Playbook](playtest.md)

---

# Development Log

- [Project Setup](devlog/2026-02-08-project-setup.md)
- [From Danmaku to Roguelike](devlog/2026-02-08-danmaku-to-roguelike.md)
- [Melee and Dash System](devlog/2026-02-10-melee-dash-system.md)
- [Room Progression and HUD](devlog/2026-02-11-room-progression.md)
- [Player Class System](devlog/2026-02-12-player-class-system.md)
- [SDL3 Migration](devlog/2026-02-12-sdl3-migration.md)
- [Steam Readiness Sprint](devlog/2026-07-03-steam-readiness-sprint.md)
- [Options Menu and Sound Effects](devlog/2026-07-05-options-and-audio.md)
- [Windows Builds and Steamworks Scaffolding](devlog/2026-07-06-windows-and-steamworks.md)
- [Victory Screen and High Scores](devlog/2026-07-07-victory-and-high-scores.md)
- [Architecture Review and Follow-up Fixes](devlog/2026-07-15-architecture-review-fixes.md)
- [Switch Port Readiness Pass](devlog/2026-09-02-switch-port-readiness.md)
- [Full Code Review Before the Content Phase](devlog/2026-10-08-pre-content-review.md)
- [Second Code Review: Open PRs and the First Playtest](devlog/2026-11-12-second-review.md)
- [Shader Direction: Proposal, Research and Plan](devlog/2026-11-24-shader-direction.md)
- [Shader Lighting: From Spike to Prototype](devlog/2026-11-29-shader-lighting-prototype.md)
- [Lighting Review, and the Direction Set](devlog/2026-12-01-direction-and-docs.md)

---

# Decisions

- [ADR-0001: C++20 with EnTT and SDL2](decisions/0001-cpp20-entt-sdl2.md)
- [ADR-0002: Fixed Timestep at 120Hz](decisions/0002-fixed-timestep-120hz.md)
- [ADR-0003: Virtual Resolution 480x270](decisions/0003-virtual-resolution-480x270.md)
- [ADR-0004: Data-Driven Patterns via JSON](decisions/0004-data-driven-patterns.md)
- [ADR-0005: No std::filesystem](decisions/0005-no-std-filesystem.md)
- [ADR-0006: No Third-Party Engine](decisions/0006-no-third-party-engine.md)
- [ADR-0007: Deferred Entity Destruction](decisions/0007-deferred-entity-destruction.md)
- [ADR-0008: Melee Disarm Over Death Drops](decisions/0008-melee-disarm-over-death-drops.md)
- [ADR-0009: Data-Driven Wave Definitions](decisions/0009-data-driven-wave-definitions.md)
- [ADR-0010: SDL_mixer for Audio](decisions/0010-sdl2-mixer-audio.md)
- [ADR-0011: Player Classes as Component Recipes](decisions/0011-class-as-component-recipe.md)
- [ADR-0012: Concussion Shot VFX](decisions/0012-concussion-shot-vfx.md)
- [ADR-0013: SDL3 Migration](decisions/0013-sdl3-migration.md)
- [ADR-0014: NPC Shop Rooms for In-Run Progression](decisions/0014-npc-shop-progression.md)
- [ADR-0015: Deferred Scene Transitions](decisions/0015-deferred-scene-transitions.md)
- [ADR-0016: Executable-Relative Asset Paths](decisions/0016-executable-relative-asset-paths.md)
- [ADR-0017: User Settings in the Platform Pref Path](decisions/0017-settings-pref-path.md)
- [ADR-0018: Bitmap Font Atlas for Text Rendering](decisions/0018-bitmap-font-text.md)
- [ADR-0019: Sound Effects on Native SDL3 Audio](decisions/0019-sdl3-native-audio.md)
- [ADR-0020: Bundled Dependency Fallback for Windows Builds](decisions/0020-bundled-dependency-fallback.md)
- [ADR-0021: Optional Steamworks Integration](decisions/0021-optional-steamworks.md)
- [ADR-0022: Ability Hits via Component Latch, with Feedback Anchors](decisions/0022-ability-latch-and-feedback-anchors.md)
- [ADR-0023: Salvage Materials and Engineer Weapon Upgrades](decisions/0023-salvage-materials-engineer-upgrades.md)
- [ADR-0024: Animation Clips from Aseprite Tag Data](decisions/0024-animation-clips-from-aseprite.md)
- [ADR-0025: Named Enemy Definitions](decisions/0025-named-enemy-definitions.md)
- [ADR-0026: Record and Replay for Playtests](decisions/0026-record-and-replay-playtests.md)
- [ADR-0027: Gamepad Layout](decisions/0027-gamepad-layout.md)
- [ADR-0028: Shader-Resolved Palette and Lighting](decisions/0028-shader-resolved-palette-lighting.md)
