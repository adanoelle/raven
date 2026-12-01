# Tilemaps and LDtk Integration

Raven uses [LDtk](https://ldtk.io) for level authoring and the
[LDtkLoader](https://github.com/Madour/LDtkLoader) C++ library to parse level
data at runtime. Levels define tile visuals, a collision grid, and named spawn
points — the building blocks for hand-crafted room templates that will feed into
roguelike room-graph generation.

## Data flow

```
assets/maps/raven.ldtk          LDtk project file (JSON)
        │
        ▼
Tilemap::load()                  tilemap_loader.cpp, uses LDtkLoader
        │
        ├─ Tiles / AutoLayer  →  vector<TileData>     pre-baked src/dest rects
        ├─ IntGrid            →  vector<bool>         collision grid (row-major)
        └─ Entities           →  vector<SpawnPoint>   named positions
        │
        ▼
GameScene                        owns Tilemap, wires systems
        │
        ├─ render_tilemap()      draws tiles before sprites
        └─ update_tile_collision()  AABB-vs-grid push-out
```

## The Tilemap class

`Tilemap` is a non-ECS class defined in `src/rendering/tilemap.hpp`. It is owned
directly by `GameScene`, not stored as an ECS entity. Individual tiles are not
entities either — they are pre-baked render data iterated in a tight loop.

### Members

| Member                    | Type                   | Purpose                                               |
| ------------------------- | ---------------------- | ----------------------------------------------------- |
| `tiles_`                  | `vector<TileData>`     | Pre-computed source rects, dest positions, flip flags |
| `collision_grid_`         | `vector<bool>`         | Row-major flat grid. `true` = solid                   |
| `spawns_`                 | `vector<SpawnPoint>`   | Named positions from the LDtk entity layer            |
| `textures_`               | `vector<SDL_Texture*>` | One texture per tileset PNG the level uses            |
| `grid_w_`, `grid_h_`      | `int`                  | Grid dimensions in cells                              |
| `cell_size_`              | `int`                  | Cell size in pixels (16)                              |
| `width_px_`, `height_px_` | `int`                  | Level dimensions in pixels                            |

### TileData

```cpp
struct TileData {
    SDL_Rect src;   // Source rect in the tileset texture.
    int dest_x;     // Destination X in world pixels.
    int dest_y;     // Destination Y in world pixels.
    bool flip_x;    // Flip horizontally.
    bool flip_y;    // Flip vertically.
    uint16_t texture; // Index into Tilemap::textures().
};
```

### SpawnPoint

```cpp
struct SpawnPoint {
    std::string name;   // e.g. "PlayerStart", "EnemySpawn"
    float x, y;         // World position in pixels.
};
```

## File split

The `Tilemap` implementation is split across two `.cpp` files for testability:

| File                 | Content                                                                                   | SDL required?                |
| -------------------- | ----------------------------------------------------------------------------------------- | ---------------------------- |
| `tilemap.cpp`        | `is_solid()`, `is_cell_solid()`, `find_spawn()`, `init_collision()`, destructor, move ops | Link only                    |
| `tilemap_loader.cpp` | `Tilemap::load()` — LDtk parsing, texture loading                                         | Yes (LDtkLoader + SDL_image) |

The test binary links both files (with SDL3, SDL3_image and LDtkLoader), since
`test_content.cpp` loads the shipped map. The `init_collision()` method lets
the other tests inject collision grids directly without needing `.ldtk` files
on disk.

## Loading a level

`Tilemap::load()` takes an SDL renderer, a path to the `.ldtk` project file, and
a level name:

```cpp
tilemap_.load(game.renderer().sdl_renderer(),
              paths::asset("assets/maps/raven.ldtk"), "Test_Room");
```

### Parsing steps

1. `ldtk::Project::loadFromFile()` parses the JSON.
2. Get the default world, then the named level.
3. Read `level->size` for pixel dimensions.
4. Iterate `level->allLayers()` in **reverse** order. LDtk stores layers
   front-to-back; reversing gives back-to-front render order.
5. For each layer, branch on type:

**Tiles / AutoLayer:**

- Load the layer's tileset PNG if it isn't loaded yet. Each tileset gets its
  own texture, and each `TileData` records which one it uses, so a level can
  mix tilesets. The path is resolved relative to the `.ldtk` file using string
  manipulation (no `std::filesystem`, per project convention).
- For each tile, pre-compute a `TileData` from `tile.getTextureRect()` and
  `tile.getPosition()`.

**IntGrid:**

- Only the layer named `Collision` (`Tilemap::COLLISION_LAYER`) is solid. For
  each of its cells, `getIntGridVal(gx, gy).value > 0` marks it solid, and its
  cell size becomes the tilemap's cell size.
- Any other IntGrid layer, such as one that only drives floor auto-tiles,
  contributes its tiles but no collision.
- A level with no `Collision` layer loads with nothing solid and logs a
  warning.

**Entities:**

- Store each entity's `getName()` and `getPosition()` as a `SpawnPoint`,
  along with its fields as text (such as an exit's `target_level`). Int,
  Float, Bool, String, Enum and FilePath fields are kept; a null value is
  left out; colours, points, entity references and arrays are ignored with a
  warning. `SpawnPoint::field_int()` reads one back as a whole number.

**Layer opacity:** a tile layer's opacity in LDtk is stored on each of its
tiles (`TileData::alpha`) and applied when drawing.

**Hidden layers:** LDtk's per-layer eye toggle is saved in the file, but it is
an editor convenience. A hidden layer's tiles are not drawn, but its collision
and entities still load, so hiding the collision layer while painting doesn't
remove collision from the game.

### Path resolution

Tileset PNG paths in the `.ldtk` file are relative to the project file itself.
The loader resolves them with:

```cpp
std::string base_dir;
auto last_slash = ldtk_path.find_last_of('/');
if (last_slash != std::string::npos) {
    base_dir = ldtk_path.substr(0, last_slash + 1);
}
std::string tex_path = base_dir + tileset.path;
```

### Multiple tilesets

Each tileset used by a level is loaded once, on first use, and
`Tilemap::textures()` holds one texture per tileset. `TileData::texture` is
the index of the texture a tile draws from. A tileset that fails to load is
reported once and its tiles are skipped.

### Graceful fallback

If the `.ldtk` file is missing or fails to parse, `load()` logs an error and
returns `false`. `is_loaded()` remains `false`, and the game continues with a
dark background — the same behavior as before tilemaps were added.

## Tile rendering

`render_tilemap()` in `src/ecs/systems/tilemap_render_system.cpp` is a free
function called in `GameScene::render()` before `render_sprites()`:

```cpp
void render_tilemap(const Tilemap& tilemap, SDL_Renderer* renderer);
```

The implementation iterates the pre-baked `tiles_` vector and calls
`SDL_RenderTextureRotated` for each tile, with float `SDL_FRect` source and
destination rects and flip flags applied via `SDL_FlipMode`. No interpolation
is needed because tiles are static.

### Render order in GameScene

```
SDL_RenderClear()       dark background (8, 8, 24)
render_tilemap()        tiles as background
render_sprites()        entities on top (layer-sorted, interpolated)
```

## Tile collision

`update_tile_collision()` in `src/ecs/systems/tile_collision_system.cpp`
resolves entity-vs-tilemap collision:

```cpp
void update_tile_collision(entt::registry& reg, const Tilemap& tilemap);
```

### Which entities collide?

The system views entities with all four of:

- `Transform2D` — current position
- `PreviousTransform` — position before movement
- `Velocity` — zeroed on collision axis
- `RectHitbox` — AABB dimensions and offset

The player gets a `RectHitbox{12, 14, 0, 2}` alongside its existing
`CircleHitbox`. The circle hitbox is for bullet collision; the rect hitbox is
for tile collision. The offset of `(0, 2)` shifts the collision box down
slightly for foot-based feel.

### AABB-vs-grid test

`Tilemap::is_solid()` converts a world-space AABB to a grid cell range and
checks each cell:

```cpp
bool Tilemap::is_solid(float x, float y, float w, float h) const {
    // Early out if entirely outside grid bounds
    if (right < 0 || bottom < 0 || x >= width_px || y >= height_px)
        return false;

    // Floor-divide for correct negative coordinate handling
    // Clamp to valid grid range
    // Check each cell in the overlapping range
    for (gy ...) for (gx ...)
        if (collision_grid_[gy * grid_w_ + gx]) return true;
    return false;
}
```

Negative coordinates use floor-division rather than C++ truncation toward zero,
which would incorrectly map `-1` to cell `0`.

### Axis-separated resolution

When an entity overlaps a solid cell after movement, the system resolves with
axis separation:

1. Try keeping X movement, revert Y to `PreviousTransform`. If the result is
   clear: accept, zero `vel.dy`.
2. Otherwise try keeping Y movement, revert X. If clear: accept, zero `vel.dx`.
3. If both axes are blocked: revert to previous position entirely, zero both
   velocity components.

This produces natural sliding along walls. Moving diagonally into a wall lets
the entity continue along the unblocked axis rather than stopping dead.

### System execution order

Tile collision runs immediately after movement, before entity-vs-entity
collision:

```
update_charged_shot      Sharpshooter charge + fire on release
update_input             input → velocity
update_dash              dash velocity override
update_melee             arc hit check, disarm
update_ground_slam       Brawler area attack
update_concussion_shot   Sharpshooter area knockback
update_shooting          aim + bullet spawn
update_emitters          enemy bullet patterns
update_ai                enemy movement (uses the tilemap)
update_player_animation  what the player is doing → clip
update_animation         tick frames
update_movement          velocity → position (snapshots PreviousTransform)
update_tile_collision    push out of solid tiles, zero blocked velocity
update_bullet_walls      destroy bullets inside solid tiles
update_collision         entity-vs-entity (circle-circle)
update_pickups           weapon + stabilizer collection
update_weapon_decay      tick decay timers
update_damage            apply damage
update_cleanup           tick lifetimes, despawn off-screen / expired entities
update_waves             wave clear check, next wave spawn
```

## LDtk project structure

The project file at `assets/maps/raven.ldtk` uses LDtk 1.5.3 format.

### Test room

| Property   | Value                    |
| ---------- | ------------------------ |
| Level name | `Test_Room`              |
| Size       | 480x272 px (30x17 cells) |
| Cell size  | 16 px                    |

### Layers (top to bottom in LDtk = front to back)

| Layer     | Type    | Content                                                    |
| --------- | ------- | ---------------------------------------------------------- |
| Entities  | Entity  | `PlayerStart`, four `EnemySpawn`s, one `Exit`, two `Fire`s |
| Overlay   | Tiles   | Moss, drawn over the stone                                 |
| Tiles     | Tiles   | Stone floor, and the cliff face below a floor edge         |
| Ground    | IntGrid | Grass (1) and Dirt (2) brushes; LDtk's rules place the tiles. Used by `Forest_Edge`, empty in the three ruins rooms ([Working with Pigment](../art/working-with-pigment.md#edges-placed-by-ldtk)) |
| Collision | IntGrid | Value 1 on border cells, 0 interior                        |

Every tile layer in a level is drawn, back to front, so a level may have
any number of them. `test_content` hides and fades both `Tiles` and
`Overlay` in `Test_Room`, and so expects that room to keep both.

`Room_02` and `Room_03` are copies of `Test_Room` with 2x2 pillars. The
three rooms are the levels of `stage_01` to `stage_03`.

A fourth level, `Forest_Edge`, is the test room of the first real area. It
uses the second tileset (`forest-edge.png`) and names its own lighting
tables. No stage uses it yet: it is reached with `just lit-live`, which
starts a lighting build there.

### Level fields

A level can carry two fields of its own, set on the level in LDtk. Both are
optional, and only builds with shader lighting act on them
([Rendering](rendering.md#shader-lighting)).

| Field      | Type   | Meaning |
| ---------- | ------ | ------- |
| `lighting` | String | Which set of lighting tables the room is lit with: `whole-game` or `forest-edge` (the ids in `LIGHTING_TABLE_SETS`, `src/rendering/lighting.hpp`). Unset, the room gets the first set |
| `ambient`  | Int    | Ramp steps added to every lit pixel; negative darkens. Unset, the room gets the default |

`Tilemap::level_field()` returns them as text. A field defined with another
type in LDtk is reported in the log and left out. `test_content` checks that
the fields are read from the shipped map.

The tiles in all three rooms were painted by a script,
`tools/ruins_test_rooms.py`, from each room's collision layer: stone
variants at random on walkable cells, a cliff face below floor edges, moss
scattered on the overlay. They show the tileset in the game and are not
level design. Rooms laid out by hand in LDtk replace them; do not run the
script on a room you have painted, because it repaints every cell.

### Entity types

| Entity        | Fields                   | Used by                                                 |
| ------------- | ------------------------ | ------------------------------------------------------- |
| `PlayerStart` | none                     | Where the player appears on entering the room           |
| `EnemySpawn`  | `index` (Int)            | Enemy positions; a stage's `spawn_index` picks the one with that `index` (the Nth, in a level where none have one) |
| `Exit`        | `target_level` (String)  | Opens when the room is cleared; leave the field null on the final room |
| `Fire`        | none                     | A fire that lights the tiles around it. Only builds with shader lighting (`RAVEN_ENABLE_SHADER_LIGHTING`) use it; others ignore it |

Every `EnemySpawn` in the shipped map carries its `index`, numbered from 0
within its room. When you add or move spawn points in LDtk, set the field
yourself and keep the numbers unique within the room: a stage's
`spawn_index` refers to that number, not to the entity's place in LDtk's
list. `test_content` checks that every `spawn_index` a stage uses has
exactly one spawn point.

### Tileset

`assets/tilesets/ruins.png` is the tileset of the three ruins rooms: 16x16
tiles in two rows, stone (floor variants and cliff faces) and moss. The first
tile of each row is empty. `assets/tilesets/forest-edge.png` is the forest
edge's, a placeholder generated from its palette until its tiles are drawn.

The sheet is exported from `art/tiles/ruins.aseprite`, which uses
Aseprite's tilemap layers. Each tilemap layer becomes one row of the sheet,
bottom layer first. After editing the source, run:

```sh
just export-tiles
```

This exports every `art/tiles/*.aseprite` to `assets/tilesets/<name>.png`.
`just export-art` leaves that folder alone. Adding tiles to the end of a
row keeps the tile numbers the map already uses; inserting or reordering
tiles changes what the rooms show.

## Spawn points

`GameScene::spawn_player()` uses `Tilemap::find_spawn()` to position the player
at the LDtk-defined `PlayerStart` entity, with a fallback to screen center if
the tilemap is not loaded or the spawn point is missing:

```cpp
float spawn_x = Renderer::VIRTUAL_WIDTH / 2.f;
float spawn_y = Renderer::VIRTUAL_HEIGHT / 2.f;
if (tilemap_.is_loaded()) {
    if (const auto* start = tilemap_.find_spawn("PlayerStart")) {
        spawn_x = start->x;
        spawn_y = start->y;
    }
}
```

## Configuration

`assets/data/config.json` has a `tilemap` section for reference:

```json
"tilemap": {
    "ldtk_project": "assets/maps/raven.ldtk",
    "default_level": "Test_Room"
}
```

Nothing reads this section. The project path is fixed in `GameScene`, and
which level a stage plays comes from the stage's own file
(`assets/data/stages/`), so a run already moves through several rooms
([Room Progression](room-progression.md)).

## Adding a new room

1. Open `assets/maps/raven.ldtk` in the LDtk editor.
2. Create a new level with the desired dimensions.
3. Paint the **Collision** IntGrid layer: value 1 for solid cells.
4. Paint the **Tiles** layer with visual tiles from the tileset.
5. Place entities in the **Entities** layer: one `PlayerStart`, an
   `EnemySpawn` for every `spawn_index` the stage uses, and at least one
   `Exit`. Set the exit's `target_level` to the next stage's level, or leave
   it null in the final room.
6. Point a stage file in `assets/data/stages/` at the level by name.
7. Save. The game loads the `.ldtk` file at runtime — no export step.
8. Run `just test`. `tests/test_content.cpp` loads every stage's level and
   fails if a level is missing, has too few spawn points or no exit, or has
   an entity inside a wall.

## Tests

`tests/test_content.cpp` loads the shipped `raven.ldtk` through the real
loader with a software renderer. It checks every stage's level, and uses
modified copies of the map to test the rules above (hidden layers, only
`Collision` is solid).

`tests/test_tilemap.cpp` covers the collision and spawn logic without requiring
SDL or `.ldtk` files. Tests use `init_collision()` to inject grids directly:

```cpp
Tilemap tm;
std::vector<bool> grid = {
    true,  true,  true,  true,
    true,  false, false, true,
    true,  false, false, true,
    true,  true,  true,  true,
};
tm.init_collision(4, 4, 16, std::move(grid));
```

### Test cases

| Test                      | What it verifies                                                                                          |
| ------------------------- | --------------------------------------------------------------------------------------------------------- |
| Tilemap collision grid    | `is_solid()` detects solid cells, returns false for empty, handles out-of-bounds, detects partial overlap |
| Tilemap cell queries      | `is_cell_solid()` returns correct values, out-of-bounds returns false                                     |
| Tilemap spawn points      | `find_spawn()` returns nullptr for unknown names                                                          |
| Tilemap properties        | `width_px()`, `height_px()`, `cell_size()`, `is_loaded()`                                                 |
| Tile collision resolution | Entity pushed out of solid tile, velocity zeroed on collision axis, free movement in open space           |

## Key files

| File                                        | Role                                                |
| ------------------------------------------- | --------------------------------------------------- |
| `src/rendering/tilemap.hpp`                 | `Tilemap`, `TileData`, `SpawnPoint` declarations    |
| `src/rendering/tilemap.cpp`                 | Collision queries, spawn lookup, grid init          |
| `src/rendering/tilemap_loader.cpp`          | `Tilemap::load()` — LDtk parsing + texture loading  |
| `src/ecs/systems/tilemap_render_system.cpp` | `render_tilemap()` — tile blitting                  |
| `src/ecs/systems/tile_collision_system.cpp` | `update_tile_collision()` — AABB-vs-grid resolution |
| `src/scenes/game_scene.cpp`                 | Loads tilemap, wires render and collision systems   |
| `assets/maps/raven.ldtk`                    | LDtk project with Test_Room level                   |
| `assets/tilesets/ruins.png`                 | The tileset (stone and moss, 16x16)                 |
| `art/tiles/ruins.aseprite`                  | Its source; `just export-tiles` exports it          |
| `tools/ruins_test_rooms.py`                 | Painted the three rooms' tiles from their collision |
| `tests/test_tilemap.cpp`                    | Collision grid and resolution tests                 |
| `cmake/Dependencies.cmake`                  | LDtkLoader CPM dependency                           |
