#include "rendering/lighting_tables.hpp"

#include "rendering/lighting.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>

namespace raven {

namespace {

/// Most ramps or steps a table can have: each is one byte of the reverse table.
constexpr int MAX_TABLE_INDEX = 256;

/// @brief Read the layers a description names into `layout`.
/// @return False, with `error` set, if the description cannot be used.
bool read_description(const std::string& text, int steps, TableLayout& layout, std::string& error) {
    const auto description = nlohmann::json::parse(text, nullptr, false);
    if (!description.is_object()) {
        error = "the description is not a JSON object";
        return false;
    }
    const auto layers = description.find("layers");
    if (layers == description.end() || !layers->is_array() || layers->empty()) {
        error = "the description names no layers";
        return false;
    }
    if (const auto levels = description.find("cubeLevels");
        levels != description.end() && *levels != REVERSE_CUBE_LEVELS) {
        error = "the description gives the colour cube " + levels->dump() + " levels, not " +
                std::to_string(REVERSE_CUBE_LEVELS);
        return false;
    }
    if (const auto described = description.find("steps");
        described != description.end() && *described != steps) {
        error = "the description gives the ramps " + described->dump() +
                " steps, but the ramps table is " + std::to_string(steps) + " wide";
        return false;
    }
    layout.layers = static_cast<int>(layers->size());
    for (int i = 1; i < layout.layers; ++i) {
        const auto& name = (*layers)[static_cast<size_t>(i)];
        if (!name.is_string()) {
            error = "a layer's name is not text";
            return false;
        }
        if (name.get_ref<const std::string&>() == COOL_LAYER_NAME) {
            layout.cool_layer = i;
        } else if (name.get_ref<const std::string&>() == WARM_LAYER_NAME) {
            layout.warm_layer = i;
        }
    }
    return true;
}

} // namespace

std::optional<TableLayout> read_table_layout(const SDL_Surface* ramps, const SDL_Surface* reverse,
                                             const std::string* description, std::string& error) {
    if (!ramps || !reverse || ramps->format != SDL_PIXELFORMAT_RGBA32 ||
        reverse->format != SDL_PIXELFORMAT_RGBA32) {
        error = "a table is missing or is not RGBA";
        return std::nullopt;
    }
    if (reverse->w != REVERSE_TABLE_SIZE || reverse->h != REVERSE_TABLE_SIZE) {
        error = "the reverse table is " + std::to_string(reverse->w) + "x" +
                std::to_string(reverse->h) + ", not " + std::to_string(REVERSE_TABLE_SIZE) +
                " square";
        return std::nullopt;
    }
    TableLayout layout;
    layout.steps = ramps->w;
    if (layout.steps < 1 || layout.steps > MAX_TABLE_INDEX) {
        error = "the ramps table is " + std::to_string(ramps->w) + " steps wide";
        return std::nullopt;
    }
    if (description) {
        if (!read_description(*description, layout.steps, layout, error)) {
            return std::nullopt;
        }
    } else {
        layout.layers = 2;
        layout.cool_layer = 1;
    }
    layout.ramps = ramps->h / layout.layers;
    if (layout.ramps < 1 || layout.ramps > MAX_TABLE_INDEX || ramps->h % layout.layers != 0) {
        error = "the ramps table is " + std::to_string(ramps->h) + " rows, which is not " +
                std::to_string(layout.layers) + " layers of ramps";
        return std::nullopt;
    }
    // Every colour the reverse table knows must name a ramp and a step
    // the ramps table has
    for (int y = 0; y < reverse->h; ++y) {
        const auto* row = static_cast<const std::uint8_t*>(reverse->pixels) +
                          static_cast<size_t>(y) * static_cast<size_t>(reverse->pitch);
        for (int x = 0; x < reverse->w; ++x) {
            const std::uint8_t* texel = row + static_cast<size_t>(x) * 4;
            if (texel[3] < 128) {
                continue; // a colour outside the palette
            }
            const int ramp = texel[0];
            const int step = texel[1];
            if (ramp >= layout.ramps || step >= layout.steps) {
                error = "the reverse table names ramp " + std::to_string(ramp) + ", step " +
                        std::to_string(step) + ", but there are " + std::to_string(layout.ramps) +
                        " ramps of " + std::to_string(layout.steps) + " steps";
                return std::nullopt;
            }
        }
    }
    return layout;
}

} // namespace raven
