#pragma once

#include <SDL3/SDL.h>

#include <optional>
#include <string>

namespace raven {

/// Width and height of the reverse table: a 64x64x64 colour cube as 8x8 slices.
inline constexpr int REVERSE_TABLE_SIZE = 512;
/// Levels a colour channel has in the reverse table's cube.
inline constexpr int REVERSE_CUBE_LEVELS = 64;

/// @brief What a set of lighting tables holds, as the lighting shader needs it.
struct TableLayout {
    int steps = 0;      ///< Steps in a ramp: the width of the ramps table.
    int ramps = 0;      ///< Ramps in one layer of the ramps table.
    int layers = 0;     ///< Layers of the ramps table; the first is the art as drawn.
    int cool_layer = 0; ///< The layer cool light reads; 0 if there is none.
    int warm_layer = 0; ///< The layer warm light reads; 0 if there is none.
};

/// @brief Check a set of lighting tables and work out its layout.
///
/// The shader reads the tables by position without checking, so anything
/// that would send it outside them is refused here: a reverse table of
/// another size, ramps that do not divide into the layers, and a reverse
/// table that names a ramp or a step the ramps table does not have.
/// @param ramps The ramps table, in SDL_PIXELFORMAT_RGBA32.
/// @param reverse The reverse table, in SDL_PIXELFORMAT_RGBA32.
/// @param description The text of the table.json that `pigment table`
///        writes beside the tables, or null for tables without one, which
///        hold the ramps twice: as drawn, then under the cool light.
/// @param error Receives what is wrong when the tables are refused.
/// @return The layout, or nullopt if the tables cannot be used.
[[nodiscard]] std::optional<TableLayout> read_table_layout(const SDL_Surface* ramps,
                                                           const SDL_Surface* reverse,
                                                           const std::string* description,
                                                           std::string& error);

} // namespace raven
