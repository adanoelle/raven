#include "rendering/tilemap.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <utility>

namespace raven {

namespace {

void destroy_textures(std::vector<SDL_Texture*>& textures) {
    for (SDL_Texture* texture : textures) {
        SDL_DestroyTexture(texture);
    }
    textures.clear();
}

} // namespace

Tilemap::~Tilemap() {
    destroy_textures(textures_);
}

Tilemap::Tilemap(Tilemap&& other) noexcept
    : textures_(std::exchange(other.textures_, {})), tiles_(std::move(other.tiles_)),
      collision_grid_(std::move(other.collision_grid_)), spawns_(std::move(other.spawns_)),
      level_fields_(std::move(other.level_fields_)), width_px_(other.width_px_),
      height_px_(other.height_px_), cell_size_(other.cell_size_), grid_w_(other.grid_w_),
      grid_h_(other.grid_h_), loaded_(other.loaded_) {
    other.loaded_ = false;
}

Tilemap& Tilemap::operator=(Tilemap&& other) noexcept {
    if (this != &other) {
        destroy_textures(textures_);
        textures_ = std::exchange(other.textures_, {});
        tiles_ = std::move(other.tiles_);
        collision_grid_ = std::move(other.collision_grid_);
        spawns_ = std::move(other.spawns_);
        level_fields_ = std::move(other.level_fields_);
        width_px_ = other.width_px_;
        height_px_ = other.height_px_;
        cell_size_ = other.cell_size_;
        grid_w_ = other.grid_w_;
        grid_h_ = other.grid_h_;
        loaded_ = other.loaded_;
        other.loaded_ = false;
    }
    return *this;
}

void Tilemap::init_collision(int w, int h, int cell, std::vector<bool> grid) {
    grid_w_ = w;
    grid_h_ = h;
    cell_size_ = cell;
    collision_grid_ = std::move(grid);
    width_px_ = w * cell;
    height_px_ = h * cell;
    loaded_ = true;
}

bool Tilemap::is_solid(float x, float y, float w, float h) const {
    if (cell_size_ <= 0 || grid_w_ <= 0 || grid_h_ <= 0) {
        return false;
    }

    // Early out if entirely outside grid bounds
    float right = x + w - 1.f;
    float bottom = y + h - 1.f;
    if (right < 0.f || bottom < 0.f || x >= static_cast<float>(width_px_) ||
        y >= static_cast<float>(height_px_)) {
        return false;
    }

    // Floor-divide to get grid coordinates, then clamp to valid range
    auto floor_div = [](int a, int b) -> int { return (a >= 0) ? a / b : (a - b + 1) / b; };
    int min_gx = std::max(0, floor_div(static_cast<int>(x), cell_size_));
    int min_gy = std::max(0, floor_div(static_cast<int>(y), cell_size_));
    int max_gx = std::min(grid_w_ - 1, floor_div(static_cast<int>(right), cell_size_));
    int max_gy = std::min(grid_h_ - 1, floor_div(static_cast<int>(bottom), cell_size_));

    for (int gy = min_gy; gy <= max_gy; ++gy) {
        for (int gx = min_gx; gx <= max_gx; ++gx) {
            if (collision_grid_[static_cast<size_t>(gy) * static_cast<size_t>(grid_w_) +
                                static_cast<size_t>(gx)]) {
                return true;
            }
        }
    }
    return false;
}

bool Tilemap::is_cell_solid(int grid_x, int grid_y) const {
    if (grid_x < 0 || grid_x >= grid_w_ || grid_y < 0 || grid_y >= grid_h_) {
        return false;
    }
    return collision_grid_[static_cast<size_t>(grid_y) * static_cast<size_t>(grid_w_) +
                           static_cast<size_t>(grid_x)];
}

bool Tilemap::has_line_of_sight(float x1, float y1, float x2, float y2) const {
    if (!loaded_) {
        return true;
    }

    float dx = x2 - x1;
    float dy = y2 - y1;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > 0.f) {
        dx /= dist;
        dy /= dist;
    }

    const float step_size = static_cast<float>(cell_size_) * 0.5f;
    const int steps = static_cast<int>(dist / step_size);

    for (int i = 1; i <= steps; ++i) {
        const float px = x1 + dx * step_size * static_cast<float>(i);
        const float py = y1 + dy * step_size * static_cast<float>(i);
        if (is_cell_solid(static_cast<int>(px) / cell_size_, static_cast<int>(py) / cell_size_)) {
            return false;
        }
    }
    return true;
}

std::optional<int> SpawnPoint::field_int(const std::string& field) const {
    const auto it = fields.find(field);
    if (it == fields.end()) {
        return std::nullopt;
    }
    const std::string& text = it->second;
    int value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

const std::string* Tilemap::level_field(const std::string& field) const {
    const auto it = level_fields_.find(field);
    return it != level_fields_.end() ? &it->second : nullptr;
}

const SpawnPoint* Tilemap::find_spawn(const std::string& name) const {
    for (const auto& sp : spawns_) {
        if (sp.name == name) {
            return &sp;
        }
    }
    return nullptr;
}

std::vector<const SpawnPoint*> Tilemap::find_all_spawns(const std::string& name) const {
    std::vector<const SpawnPoint*> result;
    for (const auto& sp : spawns_) {
        if (sp.name == name) {
            result.push_back(&sp);
        }
    }
    return result;
}

} // namespace raven
