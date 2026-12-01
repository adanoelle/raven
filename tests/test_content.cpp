// Shipped-data validation: loads the real stages, patterns, config and LDtk
// map from the source tree and checks them against each other and against
// what the code expects. A typo in content fails here instead of producing
// a softlocked room, an enemy that never fires, or a grey placeholder box.

#include "core/fs.hpp"
#include "core/string_id.hpp"
#include "ecs/components.hpp"
#include "ecs/enemy_library.hpp"
#include "ecs/systems/wave_system.hpp"
#include "patterns/pattern_library.hpp"
#include "rendering/animation_library.hpp"
#include "rendering/lighting.hpp"
#include "rendering/lighting_tables.hpp"
#include "rendering/sheet_ids.hpp"
#include "rendering/tilemap.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <entt/entt.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace raven;

namespace {

const std::string SOURCE_DIR = RAVEN_SOURCE_DIR "/";

/// @brief Read and parse a JSON file from the source tree.
nlohmann::json read_json(const std::string& relative) {
    const auto text = fs::read_text(SOURCE_DIR + relative);
    REQUIRE(text.has_value());
    return nlohmann::json::parse(*text);
}

/// @brief Whether a file exists in the source tree.
bool source_file_exists(const std::string& relative) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo((SOURCE_DIR + relative).c_str(), &info) &&
           info.type == SDL_PATHTYPE_FILE;
}

/// @brief Stage JSON files listed in the manifest, as source-relative paths.
std::vector<std::string> stage_paths() {
    const auto manifest = read_json("assets/data/stages/stage_manifest.json");
    std::vector<std::string> paths;
    for (const auto& p : manifest.at("stages")) {
        paths.push_back(p.get<std::string>());
    }
    return paths;
}

/// @brief Pattern library loaded from the shipped manifest.
PatternLibrary load_patterns(StringInterner& interner) {
    const auto manifest = read_json("assets/data/patterns/manifest.json");
    PatternLibrary patterns;
    patterns.set_interner(interner);
    for (const auto& p : manifest.at("patterns")) {
        REQUIRE(patterns.load_file(SOURCE_DIR + p.get<std::string>()));
    }
    REQUIRE_FALSE(patterns.names().empty());
    return patterns;
}

/// @brief Software renderer so Tilemap::load can create tileset textures headlessly.
struct SoftwareRenderer {
    SDL_Surface* surface = SDL_CreateSurface(16, 16, SDL_PIXELFORMAT_RGBA8888);
    SDL_Renderer* renderer = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;

    SoftwareRenderer() = default;
    SoftwareRenderer(const SoftwareRenderer&) = delete;
    SoftwareRenderer& operator=(const SoftwareRenderer&) = delete;
    SoftwareRenderer(SoftwareRenderer&&) = delete;
    SoftwareRenderer& operator=(SoftwareRenderer&&) = delete;

    ~SoftwareRenderer() {
        if (renderer) {
            SDL_DestroyRenderer(renderer);
        }
        if (surface) {
            SDL_DestroySurface(surface);
        }
    }
};

/// @brief Find a layer instance by name within a level of a parsed LDtk project.
nlohmann::json& layer_instance(nlohmann::json& project, const std::string& level,
                               const std::string& layer) {
    for (auto& lv : project.at("levels")) {
        if (lv.at("identifier") == level) {
            for (auto& li : lv.at("layerInstances")) {
                if (li.at("__identifier") == layer) {
                    return li;
                }
            }
        }
    }
    FAIL("layer '" << layer << "' not found in level '" << level << "'");
    throw std::logic_error("unreachable");
}

/// @brief Load Test_Room from a modified copy of the shipped LDtk map.
Tilemap load_modified_test_room(SDL_Renderer* renderer,
                                const std::function<void(nlohmann::json&)>& modify) {
    auto project = read_json("assets/maps/raven.ldtk");
    // The copy is written outside assets/maps/, so make tileset paths absolute
    for (auto& tileset : project.at("defs").at("tilesets")) {
        tileset["relPath"] = SOURCE_DIR + "assets/maps/" + tileset.at("relPath").get<std::string>();
    }
    modify(project);

    const std::string path = "test_tilemap_tmp.ldtk";
    REQUIRE(fs::write_text(path, project.dump()));
    Tilemap map;
    const bool loaded = map.load(renderer, path, "Test_Room");
    SDL_RemovePath(path.c_str());
    REQUIRE(loaded);
    return map;
}

/// @brief Take a field off an LDtk entity definition and all its instances.
void remove_entity_field(nlohmann::json& project, const std::string& entity,
                         const std::string& name) {
    // Rebuild an array of fields without the ones called `name`
    auto without = [&name](nlohmann::json& fields, const char* key) {
        auto kept = nlohmann::json::array();
        for (auto& field : fields) {
            if (field.at(key) != name) {
                kept.push_back(std::move(field));
            }
        }
        fields = std::move(kept);
    };
    for (auto& def : project.at("defs").at("entities")) {
        if (def.at("identifier") == entity) {
            without(def.at("fieldDefs"), "identifier");
        }
    }
    for (auto& level : project.at("levels")) {
        for (auto& layer : level.at("layerInstances")) {
            for (auto& instance : layer.at("entityInstances")) {
                if (instance.at("__identifier") == entity) {
                    without(instance.at("fieldInstances"), "__identifier");
                }
            }
        }
    }
}

/// @brief Give an LDtk entity definition a field, and each of its instances
/// in Test_Room a value for it (in entity list order). Replaces a field of
/// the same name.
void add_entity_field(nlohmann::json& project, const std::string& entity, const std::string& name,
                      const std::string& type, const std::vector<nlohmann::json>& values) {
    remove_entity_field(project, entity, name);
    const int uid = project.at("nextUid").get<int>();
    project["nextUid"] = uid + 1;
    for (auto& def : project.at("defs").at("entities")) {
        if (def.at("identifier") == entity) {
            // Start from the Exit's string field so every key LDtk writes is present
            nlohmann::json field;
            for (const auto& other : project.at("defs").at("entities")) {
                if (!other.at("fieldDefs").empty()) {
                    field = other.at("fieldDefs")[0];
                }
            }
            REQUIRE_FALSE(field.is_null());
            field["identifier"] = name;
            field["__type"] = type;
            field["type"] = "F_" + type;
            field["uid"] = uid;
            def["fieldDefs"].push_back(field);
        }
    }
    size_t next = 0;
    for (auto& instance : layer_instance(project, "Test_Room", "Entities").at("entityInstances")) {
        if (instance.at("__identifier") == entity) {
            REQUIRE(next < values.size());
            instance["fieldInstances"].push_back({{"__identifier", name},
                                                  {"__type", type},
                                                  {"__value", values[next++]},
                                                  {"__tile", nullptr},
                                                  {"defUid", uid},
                                                  {"realEditorValues", nlohmann::json::array()}});
        }
    }
}

/// @brief Whether a spawn point sits inside a solid collision cell.
bool in_solid_cell(const Tilemap& map, const SpawnPoint& sp) {
    return map.is_cell_solid(static_cast<int>(sp.x) / map.cell_size(),
                             static_cast<int>(sp.y) / map.cell_size());
}

} // namespace

TEST_CASE("Every enemy definition loads and uses a known pattern", "[content]") {
    const auto data = read_json("assets/data/enemies.json");
    EnemyLibrary enemies;
    REQUIRE(enemies.load_json(data, "enemies.json"));
    // A definition with a bad tier, archetype or value is skipped at load
    CHECK(enemies.count() == static_cast<int>(data.at("enemies").size()));

    StringInterner interner;
    const auto patterns = load_patterns(interner);
    for (const auto& name : enemies.names()) {
        const EnemyDef& def = *enemies.get(name);
        INFO("enemy: " << name);
        if (!def.pattern.empty()) {
            CHECK(patterns.get(def.pattern) != nullptr);
        }
    }
}

TEST_CASE("Every stage loads and places defined enemies", "[content]") {
    EnemyLibrary enemies;
    REQUIRE(enemies.load_json(read_json("assets/data/enemies.json"), "enemies.json"));

    const auto paths = stage_paths();
    REQUIRE_FALSE(paths.empty());

    for (const auto& path : paths) {
        INFO("stage file: " << path);
        const auto stage = read_json(path);

        StageLoader loader;
        REQUIRE(loader.load_file(SOURCE_DIR + path));
        const StageDef& loaded = *loader.get(0);

        // Entries without an enemy name are dropped at load
        REQUIRE(loaded.waves.size() == stage.at("waves").size());
        for (size_t w = 0; w < loaded.waves.size(); ++w) {
            INFO("wave: " << w);
            CHECK(loaded.waves[w].enemies.size() == stage.at("waves")[w].at("enemies").size());
            CHECK_FALSE(loaded.waves[w].enemies.empty());
            for (const auto& entry : loaded.waves[w].enemies) {
                INFO("enemy: " << entry.enemy);
                CHECK(enemies.get(entry.enemy) != nullptr);
            }
        }
    }
}

TEST_CASE("Every stage's level exists and can be played through", "[content]") {
    SoftwareRenderer sw;
    REQUIRE(sw.renderer != nullptr);

    StageLoader loader;
    const auto paths = stage_paths();
    for (const auto& path : paths) {
        REQUIRE(loader.load_file(SOURCE_DIR + path));
    }
    REQUIRE(loader.count() > 0);

    for (int i = 0; i < loader.count(); ++i) {
        const StageDef& stage = *loader.get(i);
        const StageDef* next = loader.get(i + 1);
        INFO("stage: " << stage.name << ", level: " << stage.level);

        Tilemap map;
        REQUIRE(map.load(sw.renderer, SOURCE_DIR + "assets/maps/raven.ldtk", stage.level));
        CHECK_FALSE(map.tiles().empty());
        CHECK_FALSE(map.textures().empty());

        const auto starts = map.find_all_spawns("PlayerStart");
        REQUIRE(starts.size() == 1);
        CHECK_FALSE(in_solid_cell(map, *starts[0]));

        // A spawn point for every spawn_index the stage uses: by the
        // level's own "index" field if its spawn points carry one, by
        // list position otherwise
        const auto spawns = map.find_all_spawns("EnemySpawn");
        const bool indexed = std::ranges::any_of(spawns, [](const SpawnPoint* sp) {
            return sp->field_int(systems::SPAWN_INDEX_FIELD).has_value();
        });
        // The shipped rooms number their spawn points, so editing entities
        // in LDtk can't reorder a stage's enemies
        CHECK(indexed);
        int max_index = 0;
        for (const auto& wave : stage.waves) {
            for (const auto& enemy : wave.enemies) {
                max_index = std::max(max_index, enemy.spawn_index);
                if (indexed) {
                    INFO("spawn_index: " << enemy.spawn_index);
                    CHECK(std::ranges::count_if(spawns, [&](const SpawnPoint* sp) {
                              return sp->field_int(systems::SPAWN_INDEX_FIELD) == enemy.spawn_index;
                          }) == 1);
                }
            }
        }
        if (!indexed) {
            CHECK(spawns.size() > static_cast<size_t>(max_index));
        }
        for (const auto* sp : spawns) {
            CHECK_FALSE(in_solid_cell(map, *sp));
        }

        // At least one reachable exit, pointing at the next stage's level
        const auto exits = map.find_all_spawns("Exit");
        REQUIRE_FALSE(exits.empty());
        for (const auto* exit : exits) {
            CHECK_FALSE(in_solid_cell(map, *exit));
            auto target = exit->fields.find("target_level");
            if (target != exit->fields.end() && !target->second.empty()) {
                REQUIRE(next != nullptr);
                CHECK(target->second == next->level);
            }
        }
    }
}

TEST_CASE("Every sprite sheet the code uses is registered and has its frames", "[content]") {
    const auto config = read_json("assets/data/config.json");

    struct SheetInfo {
        std::string path;
        int frame_w = 0;
        int frame_h = 0;
    };
    std::map<std::string, SheetInfo> registered;
    for (const auto& sheet : config.at("sprite_sheets")) {
        const auto id = sheet.at("id").get<std::string>();
        INFO("sheet: " << id);
        CHECK(registered.count(id) == 0); // ids are unique
        registered[id] = {sheet.at("path").get<std::string>(), sheet.at("frame_w").get<int>(),
                          sheet.at("frame_h").get<int>()};
        CHECK(source_file_exists(registered[id].path));
    }

    for (const char* id : sheets::ALL) {
        INFO("sheet id used in code: " << id);
        CHECK(registered.count(id) == 1);
    }

    // Enemy definitions name their sheets in data
    EnemyLibrary enemies;
    REQUIRE(enemies.load_json(read_json("assets/data/enemies.json"), "enemies.json"));
    for (const auto& name : enemies.names()) {
        INFO("enemy: " << name << ", sheet: " << enemies.get(name)->sheet);
        CHECK(registered.count(enemies.get(name)->sheet) == 1);
    }

    // Pattern bullets reference sheets from data
    StringInterner interner;
    const auto patterns = load_patterns(interner);
    for (const auto& name : patterns.names()) {
        for (const auto& emitter : patterns.get(name)->emitters) {
            const auto& sheet = interner.resolve(emitter.bullet_sheet);
            INFO("pattern: " << name << ", bullet_sheet: " << sheet);
            CHECK(registered.count(sheet) == 1);
        }
    }

    // Frames the code addresses by index must exist in the image
    const std::vector<std::pair<std::string, int>> frame_columns = {
        {sheets::PICKUPS, sheets::PICKUP_FRAME_WEAPON},
        {sheets::PICKUPS, sheets::PICKUP_FRAME_STABILIZER},
        {sheets::PROPS, sheets::PROP_FRAME_EXIT_CLOSED},
        {sheets::PROPS, sheets::PROP_FRAME_EXIT_OPEN},
    };
    for (const auto& [id, column] : frame_columns) {
        INFO("sheet: " << id << ", frame column: " << column);
        REQUIRE(registered.count(id) == 1);
        const auto& info = registered[id];
        SDL_Surface* image = IMG_Load((SOURCE_DIR + info.path).c_str());
        REQUIRE(image != nullptr);
        CHECK((column + 1) * info.frame_w <= image->w);
        CHECK(info.frame_h <= image->h);
        SDL_DestroySurface(image);
    }
}

TEST_CASE("Every animation export matches its sprite sheet", "[content]") {
    const auto config = read_json("assets/data/config.json");
    StringInterner interner;
    AnimationLibrary library;

    for (const auto& sheet : config.at("sprite_sheets")) {
        const auto id = sheet.at("id").get<std::string>();
        const auto animations = sheet.find("animations");
        if (animations == sheet.end()) {
            continue;
        }
        INFO("sheet: " << id);
        const auto data_path = animations->get<std::string>();
        REQUIRE(source_file_exists(data_path));

        const int fw = sheet.at("frame_w").get<int>();
        const int fh = sheet.at("frame_h").get<int>();
        const StringId sheet_id = interner.intern(id);
        REQUIRE(library.load_file(sheet_id, SOURCE_DIR + data_path, fw, fh, interner));
        REQUIRE(library.has_sheet(sheet_id));

        SDL_Surface* image = IMG_Load((SOURCE_DIR + sheet.at("path").get<std::string>()).c_str());
        REQUIRE(image != nullptr);
        const int image_w = image->w;
        const int image_h = image->h;
        SDL_DestroySurface(image);

        // A stale export (PNG re-exported without its JSON) shows up as a size mismatch
        const auto data = read_json(data_path);
        CHECK(data.at("meta").at("size").at("w").get<int>() == image_w);
        CHECK(data.at("meta").at("size").at("h").get<int>() == image_h);

        for (const auto& tag : data.at("meta").at("frameTags")) {
            const auto name = tag.at("name").get<std::string>();
            INFO("tag: " << name);
            const auto* clip = library.get(sheet_id, interner.intern(name));
            REQUIRE(clip != nullptr);
            for (const auto& frame : clip->frames) {
                CHECK((frame.frame_x + 1) * fw <= image_w);
                CHECK((frame.frame_y + 1) * fh <= image_h);
            }
        }
    }

    // Player characters need at least these to look alive
    for (const char* id : {sheets::PLAYER, sheets::KNIGHT}) {
        INFO("player sheet: " << id);
        CHECK(library.get(interner.intern(id), interner.intern(clips::IDLE)) != nullptr);
        CHECK(library.get(interner.intern(id), interner.intern(clips::WALK)) != nullptr);
    }
}

TEST_CASE("Every sound effect has a config entry and a file", "[content]") {
    const auto config = read_json("assets/data/config.json");
    const auto& sounds = config.at("sounds");

    for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
        const std::string name = sfx_sound_name(static_cast<Sfx>(i));
        INFO("sound: " << name);
        REQUIRE(sounds.contains(name));
        REQUIRE(sounds.at(name).is_string());
        CHECK(source_file_exists(sounds.at(name).get<std::string>()));
    }
}

// ── LDtk import rules (the shipped map serves as the fixture) ───────

TEST_CASE("A level's own lighting fields are read", "[tilemap]") {
    SoftwareRenderer sw;
    REQUIRE(sw.renderer);
    const std::string project = SOURCE_DIR + "assets/maps/raven.ldtk";

    // The forest edge names its tables and its ambient light (Int fields come as text)
    Tilemap forest;
    REQUIRE(forest.load(sw.renderer, project, "Forest_Edge"));
    const std::string* lighting = forest.level_field(Tilemap::LIGHTING_FIELD);
    REQUIRE(lighting);
    CHECK(*lighting == "forest-edge");
    const std::string* ambient = forest.level_field(Tilemap::AMBIENT_FIELD);
    REQUIRE(ambient);
    CHECK(*ambient == "-1");

    // A level that sets neither field has neither
    Tilemap plain;
    REQUIRE(plain.load(sw.renderer, project, "Test_Room"));
    CHECK(plain.level_field(Tilemap::LIGHTING_FIELD) == nullptr);
    CHECK(plain.level_field(Tilemap::AMBIENT_FIELD) == nullptr);

    // Loading another level forgets the last one's fields
    REQUIRE(forest.load(sw.renderer, project, "Test_Room"));
    CHECK(forest.level_field(Tilemap::LIGHTING_FIELD) == nullptr);
    CHECK(forest.level_field(Tilemap::AMBIENT_FIELD) == nullptr);
}

TEST_CASE("Hidden LDtk layers keep their collision and entities", "[tilemap]") {
    SoftwareRenderer sw;
    auto map = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        layer_instance(project, "Test_Room", "Collision")["visible"] = false;
        layer_instance(project, "Test_Room", "Entities")["visible"] = false;
    });

    CHECK(map.is_cell_solid(0, 0)); // outer wall
    CHECK(map.find_spawn("PlayerStart") != nullptr);
    CHECK_FALSE(map.tiles().empty());
}

TEST_CASE("Hidden LDtk tile layers are not drawn", "[tilemap]") {
    SoftwareRenderer sw;
    auto map = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        // The room draws stone on "Tiles" and moss on "Overlay"
        layer_instance(project, "Test_Room", "Tiles")["visible"] = false;
        layer_instance(project, "Test_Room", "Overlay")["visible"] = false;
    });

    CHECK(map.tiles().empty());
    CHECK(map.is_cell_solid(0, 0));
}

TEST_CASE("Only the IntGrid layer named Collision is solid", "[tilemap]") {
    SoftwareRenderer sw;
    auto map = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        // Rename the collision layer, as if it were a floor layer for auto-tiling
        for (auto& def : project.at("defs").at("layers")) {
            if (def.at("identifier") == Tilemap::COLLISION_LAYER) {
                def["identifier"] = "Floor";
            }
        }
        for (auto& lv : project.at("levels")) {
            for (auto& li : lv.at("layerInstances")) {
                if (li.at("__identifier") == Tilemap::COLLISION_LAYER) {
                    li["__identifier"] = "Floor";
                }
            }
        }
    });

    CHECK_FALSE(map.is_cell_solid(0, 0));
    CHECK(map.cell_size() == 16);
}

TEST_CASE("LDtk layer opacity reaches the tiles", "[tilemap]") {
    SoftwareRenderer sw;
    auto opaque = load_modified_test_room(sw.renderer, [](nlohmann::json&) {});
    REQUIRE_FALSE(opaque.tiles().empty());
    CHECK(opaque.tiles()[0].alpha == 255);

    auto faded = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        layer_instance(project, "Test_Room", "Tiles")["__opacity"] = 0.5;
        layer_instance(project, "Test_Room", "Overlay")["__opacity"] = 0.5;
    });
    REQUIRE_FALSE(faded.tiles().empty());
    for (const auto& tile : faded.tiles()) {
        CHECK(tile.alpha == 128);
    }
}

TEST_CASE("LDtk entity fields other than strings are read", "[tilemap]") {
    SoftwareRenderer sw;
    auto map = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        add_entity_field(project, "EnemySpawn", "index", "Int", {3, 2, 1, 0});
        add_entity_field(project, "EnemySpawn", "elite", "Bool", {true, false, false, false});
        add_entity_field(project, "EnemySpawn", "delay", "Float", {1.5, nullptr, 0.0, 0.0});
    });

    const auto spawns = map.find_all_spawns("EnemySpawn");
    REQUIRE(spawns.size() == 4);
    CHECK(spawns[0]->field_int("index") == 3);
    CHECK(spawns[3]->field_int("index") == 0);
    CHECK(spawns[0]->fields.at("elite") == "true");
    CHECK(spawns[1]->fields.at("elite") == "false");
    CHECK(std::stof(spawns[0]->fields.at("delay")) == 1.5f);

    // A null value is left out, and text is not a number
    CHECK_FALSE(spawns[1]->fields.contains("delay"));
    CHECK_FALSE(spawns[0]->field_int("elite").has_value());
    CHECK_FALSE(spawns[0]->field_int("no_such_field").has_value());

    // The Exit's string field still comes through
    const auto exits = map.find_all_spawns("Exit");
    REQUIRE_FALSE(exits.empty());
    CHECK(exits[0]->fields.contains("target_level"));
}

TEST_CASE("spawn_index follows the spawn points' index field when they have one", "[tilemap]") {
    SoftwareRenderer sw;
    StageDef stage;
    stage.name = "indexed";
    stage.level = "Test_Room";
    stage.waves.push_back(WaveDef{{{0, "grunt"}}});

    EnemyLibrary enemies;
    REQUIRE(enemies.load_json(
        {{"enemies",
          {{"grunt",
            {{"tier", "grunt"}, {"sheet", "enemies"}, {"ai", {{"archetype", "chaser"}}}}}}}}));
    PatternLibrary patterns;

    auto spawn_position = [&](const Tilemap& map) {
        entt::registry reg;
        reg.ctx().emplace<StringInterner>();
        systems::spawn_wave(reg, map, stage, 0, patterns, enemies);
        auto view = reg.view<Enemy, Transform2D>();
        REQUIRE(view.size_hint() == 1);
        const auto& tf = view.get<Transform2D>(view.front());
        return std::pair{tf.x, tf.y};
    };

    // With no index field, spawn_index 0 is the first EnemySpawn in the list
    auto plain = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        remove_entity_field(project, "EnemySpawn", "index");
    });
    const auto plain_spawns = plain.find_all_spawns("EnemySpawn");
    REQUIRE(plain_spawns.size() == 4);
    REQUIRE_FALSE(plain_spawns[0]->field_int("index").has_value());
    CHECK(spawn_position(plain) == std::pair{plain_spawns[0]->x, plain_spawns[0]->y});

    // Numbered in reverse, spawn_index 0 is the last one in the list:
    // the numbers decide, wherever LDtk keeps the entity
    auto indexed = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        add_entity_field(project, "EnemySpawn", "index", "Int", {3, 2, 1, 0});
    });
    const auto spawns = indexed.find_all_spawns("EnemySpawn");
    CHECK(spawn_position(indexed) == std::pair{spawns[3]->x, spawns[3]->y});
}

TEST_CASE("A level field of the wrong type is left out, and the level still loads", "[tilemap]") {
    SoftwareRenderer sw;
    REQUIRE(sw.renderer);

    /// Set one of Test_Room's own fields, as LDtk would write it.
    const auto set_field = [](nlohmann::json& project, const std::string& name,
                              const std::string& type, const nlohmann::json& value) {
        for (auto& def : project.at("defs").at("levelFields")) {
            if (def.at("identifier") == name) {
                def["__type"] = type;
                def["type"] = "F_" + type;
            }
        }
        for (auto& level : project.at("levels")) {
            for (auto& field : level.at("fieldInstances")) {
                if (field.at("__identifier") == name) {
                    field["__type"] = type;
                    if (level.at("identifier") == "Test_Room") {
                        field["__value"] = value;
                    }
                }
            }
        }
    };

    // As the game expects them: both are read, the Int as text
    const Tilemap right = load_modified_test_room(sw.renderer, [&](nlohmann::json& project) {
        set_field(project, Tilemap::LIGHTING_FIELD, "String", "forest-edge");
        set_field(project, Tilemap::AMBIENT_FIELD, "Int", -6);
    });
    REQUIRE(right.level_field(Tilemap::LIGHTING_FIELD));
    CHECK(*right.level_field(Tilemap::LIGHTING_FIELD) == "forest-edge");
    REQUIRE(right.level_field(Tilemap::AMBIENT_FIELD));
    CHECK(*right.level_field(Tilemap::AMBIENT_FIELD) == "-6");

    // The ambient light defined as a Float: left out, the other still read
    const Tilemap wrong = load_modified_test_room(sw.renderer, [&](nlohmann::json& project) {
        set_field(project, Tilemap::LIGHTING_FIELD, "String", "forest-edge");
        set_field(project, Tilemap::AMBIENT_FIELD, "Float", -6.5);
    });
    CHECK(wrong.level_field(Tilemap::AMBIENT_FIELD) == nullptr);
    REQUIRE(wrong.level_field(Tilemap::LIGHTING_FIELD));

    // A project that defines neither field loads as before
    const Tilemap none = load_modified_test_room(sw.renderer, [](nlohmann::json& project) {
        project.at("defs").at("levelFields") = nlohmann::json::array();
        for (auto& level : project.at("levels")) {
            level.at("fieldInstances") = nlohmann::json::array();
        }
    });
    CHECK(none.level_field(Tilemap::LIGHTING_FIELD) == nullptr);
    CHECK(none.level_field(Tilemap::AMBIENT_FIELD) == nullptr);
}

// ── Lighting tables ─────────────────────────────────────────────────

TEST_CASE("Every set of lighting tables can be lit with", "[content][lighting]") {
    /// Load a table as the lighting pass does.
    const auto load = [](const std::string& relative) {
        SDL_Surface* loaded = IMG_Load((SOURCE_DIR + relative).c_str());
        SDL_Surface* rgba = loaded ? SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32) : nullptr;
        SDL_DestroySurface(loaded);
        return rgba;
    };
    for (const LightingTableSet& set : LIGHTING_TABLE_SETS) {
        INFO("table set: " << set.id);
        const std::string directory = set.directory;
        SDL_Surface* ramps = load(directory + "/ramps.png");
        SDL_Surface* reverse = load(directory + "/reverse.png");
        REQUIRE(ramps);
        REQUIRE(reverse);
        CHECK(source_file_exists(directory + "/table.json") == set.described);
        std::optional<std::string> description;
        if (set.described) {
            description = fs::read_text(SOURCE_DIR + directory + "/table.json");
            REQUIRE(description);
        }
        std::string error;
        const auto layout =
            read_table_layout(ramps, reverse, description ? &*description : nullptr, error);
        INFO("refused because: " << error);
        CHECK(layout);
        // Enemy fire is cool light everywhere, so every set must tint it
        if (layout) {
            CHECK(layout->cool_layer > 0);
        }
        SDL_DestroySurface(ramps);
        SDL_DestroySurface(reverse);
    }
}

TEST_CASE("Every level's lighting is a set of tables the game has", "[content][lighting]") {
    const auto project = read_json("assets/maps/raven.ldtk");
    for (const auto& level : project.at("levels")) {
        for (const auto& field : level.at("fieldInstances")) {
            if (field.at("__identifier") != Tilemap::LIGHTING_FIELD ||
                field.at("__value").is_null()) {
                continue;
            }
            INFO("level: " << level.at("identifier").get<std::string>());
            REQUIRE(field.at("__value").is_string());
            CHECK(table_set_named(field.at("__value").get<std::string>()) >= 0);
        }
    }
}
