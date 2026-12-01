#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace raven {

/// @brief Pre-baked tile render data referencing a source rect in a tileset texture.
struct TileData {
    SDL_Rect src{};       ///< Source rect in the tileset texture.
    int dest_x = 0;       ///< Destination X position in world pixels.
    int dest_y = 0;       ///< Destination Y position in world pixels.
    bool flip_x = false;  ///< Flip tile horizontally.
    bool flip_y = false;  ///< Flip tile vertically.
    uint16_t texture = 0; ///< Index into Tilemap::textures() of this tile's tileset.
    uint8_t alpha = 255;  ///< Its layer's opacity in LDtk (255 is opaque).
};

/// @brief Named spawn point extracted from an LDtk entity layer.
struct SpawnPoint {
    std::string name; ///< Entity identifier (e.g. "PlayerStart", "EnemySpawn").
    float x;          ///< World X position in pixels.
    float y;          ///< World Y position in pixels.
    /// Custom LDtk entity fields, as text. Int, Float, Bool ("true" or
    /// "false"), String, Enum (the value's name) and FilePath fields are
    /// kept; null values and other field types are left out.
    std::unordered_map<std::string, std::string> fields;

    /// @brief Read a field as a whole number.
    /// @param field The field's identifier in LDtk.
    /// @return The value, or nothing if the field is absent or not a whole number.
    [[nodiscard]] std::optional<int> field_int(const std::string& field) const;
};

/// @brief Tilemap loaded from an LDtk project. Holds pre-baked render data,
/// a collision grid, and spawn points. Owned by GameScene, not an ECS entity.
///
/// Only the IntGrid layer named COLLISION_LAYER is solid; other IntGrid
/// layers contribute their auto-tiles but no collision. LDtk's per-layer
/// visibility toggle hides a layer's tiles only, never its collision or
/// entities, since it is an editor convenience.
class Tilemap {
  public:
    /// @brief Identifier of the IntGrid layer whose non-zero cells are solid.
    static constexpr const char* COLLISION_LAYER = "Collision";

    /// @brief The level's lighting table set: a String field, an id from
    /// LIGHTING_TABLE_SETS. Null leaves the default.
    static constexpr const char* LIGHTING_FIELD = "lighting";
    /// @brief The level's ambient light in ramp steps: an Int field,
    /// negative darkens. Null leaves the default.
    static constexpr const char* AMBIENT_FIELD = "ambient";

    Tilemap() = default;
    ~Tilemap();

    Tilemap(const Tilemap&) = delete;
    Tilemap& operator=(const Tilemap&) = delete;
    Tilemap(Tilemap&& other) noexcept;
    Tilemap& operator=(Tilemap&& other) noexcept;

    /// @brief Load a level from an LDtk project file.
    /// @param renderer SDL renderer for texture creation.
    /// @param ldtk_path Path to the .ldtk project file.
    /// @param level_name Name of the level to load.
    /// @return True on success.
    bool load(SDL_Renderer* renderer, const std::string& ldtk_path, const std::string& level_name);

#ifdef RAVEN_ENABLE_SHADER_LIGHTING
    /// @brief Draw one picture in place of the level's tiles.
    ///
    /// For looking at a painted mockup of an area under the game's lighting
    /// before it is cut into tiles. The loaded level keeps its entities;
    /// only its outermost ring of cells stays solid, since the picture's
    /// layout is not the level's.
    /// @param renderer SDL renderer for texture creation.
    /// @param picture_path Path to a PNG, drawn from the level's top left.
    /// @return True if the picture was loaded; the level is unchanged if not.
    bool show_picture(SDL_Renderer* renderer, const std::string& picture_path);
#endif

    /// @brief Initialise the collision grid directly (for tests and procedural gen).
    /// @param w Grid width in cells.
    /// @param h Grid height in cells.
    /// @param cell Cell size in pixels.
    /// @param grid Row-major solid flags (true = solid).
    void init_collision(int w, int h, int cell, std::vector<bool> grid);

    /// @brief Test if an AABB overlaps any solid cell.
    /// @param x Left edge in world pixels.
    /// @param y Top edge in world pixels.
    /// @param w Width in pixels.
    /// @param h Height in pixels.
    /// @return True if any overlapping cell is solid.
    [[nodiscard]] bool is_solid(float x, float y, float w, float h) const;

    /// @brief Test if a specific grid cell is solid.
    /// @param grid_x Column index.
    /// @param grid_y Row index.
    /// @return True if the cell is solid, false if empty or out of bounds.
    [[nodiscard]] bool is_cell_solid(int grid_x, int grid_y) const;

    /// @brief Test whether a straight line between two points is free of solid cells.
    ///
    /// Steps along the line in half-cell increments.
    /// @param x1 Start X in world pixels.
    /// @param y1 Start Y in world pixels.
    /// @param x2 End X in world pixels.
    /// @param y2 End Y in world pixels.
    /// @return True if no solid cell lies on the line, or no map is loaded.
    [[nodiscard]] bool has_line_of_sight(float x1, float y1, float x2, float y2) const;

    /// @brief Find a spawn point by name.
    /// @param name Spawn point identifier.
    /// @return Pointer to the spawn point, or nullptr if not found.
    [[nodiscard]] const SpawnPoint* find_spawn(const std::string& name) const;

    /// @brief Find all spawn points matching a name.
    /// @param name Spawn point identifier to match.
    /// @return Vector of pointers to matching spawn points.
    [[nodiscard]] std::vector<const SpawnPoint*> find_all_spawns(const std::string& name) const;

    /// @brief Read one of the level's own custom fields, set on the level in LDtk.
    ///
    /// Only LIGHTING_FIELD and AMBIENT_FIELD are read; Int fields come as text.
    /// A field of another type than the game expects is reported and left out.
    /// @param field The field's identifier in LDtk.
    /// @return The value, or nullptr if the level has no such field or it is null.
    [[nodiscard]] const std::string* level_field(const std::string& field) const;

    /// @brief Level width in pixels.
    [[nodiscard]] int width_px() const { return width_px_; }

    /// @brief Level height in pixels.
    [[nodiscard]] int height_px() const { return height_px_; }

    /// @brief Grid cell size in pixels.
    [[nodiscard]] int cell_size() const { return cell_size_; }

    /// @brief Whether a level has been successfully loaded.
    [[nodiscard]] bool is_loaded() const { return loaded_; }

    /// @brief Pre-baked tile render data.
    [[nodiscard]] const std::vector<TileData>& tiles() const { return tiles_; }

    /// @brief Tileset textures, indexed by TileData::texture (empty unless loaded via load()).
    [[nodiscard]] const std::vector<SDL_Texture*>& textures() const { return textures_; }

  private:
    std::vector<SDL_Texture*> textures_;
    std::vector<TileData> tiles_;
    std::vector<bool> collision_grid_; ///< Row-major, true = solid.
    std::vector<SpawnPoint> spawns_;
    std::unordered_map<std::string, std::string> level_fields_;
    int width_px_ = 0;
    int height_px_ = 0;
    int cell_size_ = 0;
    int grid_w_ = 0;
    int grid_h_ = 0;
    bool loaded_ = false;
};

} // namespace raven
