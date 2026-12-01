#!/usr/bin/env python3
"""Build placeholder tiles and a test room for the forest edge.

    python3 tools/forest_edge_test_room.py

A test, so the forest edge's palette can be seen lit in the game before any
of its art is drawn. It writes two things:

  assets/tilesets/forest-edge.png   Placeholder tiles, one or more for each
                                    ramp of the palette.
  assets/maps/raven.ldtk            A level "Forest_Edge" laid out from the
                                    map below, added or replaced; and a
                                    layer "Ground" whose rules place the
                                    grass and dirt tiles (see RULES).

Every pixel of every tile is a swatch of the palette, read from
assets/data/lighting/forest-edge/table.json (written by `just
lighting-tables`), or the outline colour. So the tiles change with the
palette: rerun this after changing a ramp's swatches. The shader finds a
pixel's ramp from its colour, so nothing here may use a colour of its own.

The tiles are noise and a few strokes, not art, and the room is not a level
design. Both are random with a fixed seed, so a rerun with the same palette
gives the same files.

Needs Pillow.
"""

import copy
import json
import random
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
MAP = ROOT / "assets" / "maps" / "raven.ldtk"
TABLE = ROOT / "assets" / "data" / "lighting" / "forest-edge" / "table.json"
TILESET = ROOT / "assets" / "tilesets" / "forest-edge.png"
TILESET_REL = "../tilesets/forest-edge.png"
LEVEL = "Forest_Edge"
TEMPLATE_LEVEL = "Test_Room"

TILE = 16
OUTLINE = (10, 7, 9)  # dark enough that the lighting tables count it as outline

# The room, 30 by 17 cells.
#   .  grass          ,  dirt path      s  stone floor    m  mossy stone floor
#   #  ruin wall      T  tree canopy    ~  water          (the last three are solid)
ROOM = [
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "TTT....TT.........######....TT",
    "TT.......,........#ssss#.....T",
    "T........,........#smss#.....T",
    "T....~~..,........#ssss......T",
    "T...~~~~.,,,,,,,,,,ssms#.....T",
    "T...~~~~......,...#ssss#.....T",
    "T....~~.......,...###.##...TTT",
    "T.............,.....m.......TT",
    "T.....TT......,,,,,,,,.......T",
    "T.....TT.............,.......T",
    "T....................,..ss...T",
    "TT...........mm......,.smms..T",
    "TT..........mssm.....,..ss...T",
    "T............mm......,,,,,...T",
    "TTT.....TT................TTTT",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
]
SOLID = "#T~"

# Entities, in cells. The enemy spawns keep the indices the stages use.
PLAYER_START = (10, 10)
ENEMY_SPAWNS = [(3, 2), (27, 4), (3, 13), (27, 13)]
EXIT = (15, 1)
# No fire stands within reach of the pond: the warm light is the opposite of
# the Water ramp's blue and turns it grey (adanoelle/pigment#76).
FIRES = [(20, 4), (12, 7), (14, 13)]  # in the ruin, in the clearing, on the stone circle

# Tiles in the sheet, in order. Ground tiles are opaque; overlay tiles are
# drawn over them and are mostly transparent.
GROUND = [
    "grass_a", "grass_b", "grass_c", "dirt_a", "dirt_b", "stone_a", "stone_b",
    "mossy_stone", "wall_top", "wall_face", "water_a", "water_b", "water_deep",
    "canopy_a", "canopy_b", "canopy_edge",
    "grass_edge_top", "grass_edge_side", "grass_corner",
]  # fmt: skip
# The last three are grass growing over the edge of a neighbouring cell.
# They are mostly transparent and are placed by the rules below, flipped as
# needed: the top edge also serves as the bottom, the side as both sides,
# and the corner as all four.
OVERLAY = ["tuft", "tall_grass", "pebbles", "moss_patch", "fern", "leaves"]
# The sheet has one row for each list. The first slot of a row is left
# empty, as in a sheet exported from Aseprite's tilemap layers
# (tools/export_tileset.sh), so art drawn in art/tiles/forest-edge.aseprite
# exports to the same layout.
COLUMNS = len(GROUND) + 1
ROWS = 2
SOURCE = ROOT / "art" / "tiles" / "forest-edge.aseprite"


def load_palette():
    """Ramp name to its drawn swatches as RGB, dark to light."""
    if not TABLE.exists():
        sys.exit(f"{TABLE} is missing: run `just lighting-tables` first")
    table = json.loads(TABLE.read_text(encoding="utf-8"))
    palette = {}
    for ramp in table["ramps"]:
        colours = [d["color"] for d in ramp["drawn"]]
        palette[ramp["name"]] = [
            tuple(int(c[i : i + 2], 16) for i in (1, 3, 5)) for c in colours
        ]
    # A palette may leave out a ramp the tiles ask for and name another to
    # stand in: moss drawn in the grass's greens, earth in the path's.
    for name, stand_in in (("Moss", "Grass"), ("Earth", "Path")):
        if name not in palette and stand_in in palette:
            palette[name] = palette[stand_in]
    wanted = ["Stone", "Moss", "Canopy", "Grass", "Earth", "Water"]
    missing = [name for name in wanted if len(palette.get(name, [])) < 4]
    if missing:
        sys.exit(f"The palette needs ramps of four or more lit swatches called: {missing}")
    return palette


def pick(ramp, position):
    """A swatch by its place along the ramp, 0 darkest to 1 lightest."""
    return ramp[min(len(ramp) - 1, max(0, round(position * (len(ramp) - 1))))]


def speckle(tile, rng, colour, share):
    for y in range(TILE):
        for x in range(TILE):
            if rng.random() < share:
                tile[y][x] = colour


def strokes(tile, rng, colour, count, length, vertical):
    """Short straight strokes; a blank tile shows through between them."""
    for _ in range(count):
        x, y = rng.randrange(TILE), rng.randrange(TILE)
        for step in range(rng.randint(1, length)):
            px, py = (x, y - step) if vertical else (x + step, y)
            if 0 <= px < TILE and 0 <= py < TILE:
                tile[py][px] = colour


def blobs(tile, rng, colour, count, radius):
    for _ in range(count):
        cx, cy = rng.randrange(TILE), rng.randrange(TILE)
        r = rng.uniform(radius * 0.6, radius)
        for y in range(TILE):
            for x in range(TILE):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    tile[y][x] = colour


def filled(colour):
    return [[colour] * TILE for _ in range(TILE)]


def draw_tile(name, palette, rng):
    stone, moss, canopy = palette["Stone"], palette["Moss"], palette["Canopy"]
    grass, earth, water = palette["Grass"], palette["Earth"], palette["Water"]

    if name in ("grass_edge_top", "grass_edge_side", "grass_corner"):
        tile = [[None] * TILE for _ in range(TILE)]
        if name == "grass_corner":
            for y in range(TILE):
                for x in range(TILE):
                    if x * x + y * y <= 14:
                        tile[y][x] = pick(grass, 0.5)
                    elif x * x + y * y <= 22:
                        tile[y][x] = pick(grass, 0.25)
        else:
            depth = 3
            for along in range(TILE):
                depth = min(5, max(2, depth + rng.choice((-1, 0, 0, 1))))
                for across in range(depth):
                    colour = pick(grass, 0.25 if across == depth - 1 else 0.5)
                    if name == "grass_edge_top":
                        tile[across][along] = colour
                    else:
                        tile[along][across] = colour
    elif name.startswith("grass"):
        tile = filled(pick(grass, 0.5))
        speckle(tile, rng, pick(grass, 0.25), 0.10)
        strokes(tile, rng, pick(grass, 0.75), 7, 3, vertical=True)
        if name == "grass_b":
            strokes(tile, rng, pick(grass, 1.0), 3, 2, vertical=True)
        if name == "grass_c":
            blobs(tile, rng, pick(grass, 0.25), 2, 3)
            speckle(tile, rng, pick(grass, 0.0), 0.03)
    elif name.startswith("dirt"):
        tile = filled(pick(earth, 0.5))
        speckle(tile, rng, pick(earth, 0.25), 0.10)
        speckle(tile, rng, pick(earth, 0.75), 0.07)
        if name == "dirt_b":
            blobs(tile, rng, pick(earth, 0.25), 2, 2)
            speckle(tile, rng, pick(earth, 1.0), 0.02)
    elif name in ("stone_a", "stone_b", "mossy_stone"):
        tile = filled(pick(stone, 0.6))
        speckle(tile, rng, pick(stone, 0.4), 0.08)
        for i in range(TILE):  # a slab: lit top and left, shaded bottom and right
            tile[0][i] = tile[i][0] = pick(stone, 0.8)
            tile[TILE - 1][i] = tile[i][TILE - 1] = pick(stone, 0.4)
        if name == "stone_b":
            strokes(tile, rng, pick(stone, 0.2), 3, 5, vertical=False)
            strokes(tile, rng, pick(stone, 0.2), 2, 4, vertical=True)
        if name == "mossy_stone":
            blobs(tile, rng, pick(moss, 0.5), 3, 3)
            speckle(tile, rng, pick(moss, 0.25), 0.05)
            speckle(tile, rng, pick(moss, 1.0), 0.04)
    elif name == "wall_top":
        tile = filled(pick(stone, 0.8))
        speckle(tile, rng, pick(stone, 1.0), 0.12)
        speckle(tile, rng, pick(stone, 0.6), 0.06)
        for i in range(TILE):
            tile[0][i] = pick(stone, 1.0)
            tile[TILE - 1][i] = pick(stone, 0.4)
    elif name == "wall_face":
        tile = filled(pick(stone, 0.2))
        speckle(tile, rng, pick(stone, 0.0), 0.10)
        for y in (5, 10):  # courses of blocks
            for x in range(TILE):
                tile[y][x] = pick(stone, 0.0)
        for y0, offset in ((0, 4), (6, 11), (11, 7)):
            for y in range(y0, min(y0 + 5, TILE)):
                tile[y][offset] = pick(stone, 0.0)
        for x in range(TILE):
            tile[TILE - 1][x] = OUTLINE
    elif name.startswith("water"):
        deep = name == "water_deep"
        tile = filled(pick(water, 0.0 if deep else 0.34))
        strokes(tile, rng, pick(water, 0.34 if deep else 0.67), 5, 4, vertical=False)
        if name == "water_b":
            strokes(tile, rng, pick(water, 1.0), 2, 2, vertical=False)
        if deep:
            speckle(tile, rng, pick(water, 0.67), 0.02)
    elif name.startswith("canopy"):
        tile = filled(pick(canopy, 0.5))
        blobs(tile, rng, pick(canopy, 0.25), 3, 4)
        blobs(tile, rng, pick(canopy, 0.75), 3, 3)
        speckle(tile, rng, pick(canopy, 1.0), 0.05)
        if name == "canopy_b":
            blobs(tile, rng, pick(canopy, 0.0), 2, 3)
        if name == "canopy_edge":  # the canopy's lower edge, in shadow
            for y in range(TILE - 5, TILE):
                for x in range(TILE):
                    if rng.random() < 0.7:
                        tile[y][x] = pick(canopy, 0.0)
            for x in range(TILE):
                tile[TILE - 1][x] = OUTLINE
    elif name == "tuft":
        tile = filled(None)
        strokes(tile, rng, pick(grass, 0.75), 5, 4, vertical=True)
        strokes(tile, rng, pick(grass, 1.0), 3, 3, vertical=True)
    elif name == "tall_grass":
        tile = filled(None)
        strokes(tile, rng, pick(grass, 0.25), 8, 7, vertical=True)
        strokes(tile, rng, pick(grass, 0.75), 8, 6, vertical=True)
        strokes(tile, rng, pick(grass, 1.0), 4, 4, vertical=True)
    elif name == "pebbles":
        tile = filled(None)
        blobs(tile, rng, pick(stone, 0.6), 3, 2)
        for y in range(TILE):
            for x in range(TILE - 1):
                if tile[y][x] is not None and tile[y][x + 1] is None:
                    tile[y][x] = pick(stone, 0.2)
    elif name == "moss_patch":
        tile = filled(None)
        blobs(tile, rng, pick(moss, 0.5), 3, 3)
        for y in range(TILE):
            for x in range(TILE):
                if tile[y][x] is not None and rng.random() < 0.25:
                    tile[y][x] = pick(moss, rng.choice([0.0, 0.75, 1.0]))
    elif name == "fern":
        tile = filled(None)
        strokes(tile, rng, pick(canopy, 0.25), 5, 6, vertical=True)
        strokes(tile, rng, pick(canopy, 0.75), 6, 5, vertical=False)
        strokes(tile, rng, pick(canopy, 1.0), 3, 3, vertical=False)
    elif name == "leaves":
        tile = filled(None)
        fallen = palette.get("Wood", earth)  # dead leaves, in the wood's browns if it has any
        strokes(tile, rng, pick(fallen, 0.75), 4, 2, vertical=False)
        strokes(tile, rng, pick(fallen, 1.0), 3, 2, vertical=False)
        strokes(tile, rng, pick(fallen, 0.0), 2, 2, vertical=False)
    else:
        raise ValueError(name)
    return tile


def build_tileset(palette):
    rng = random.Random(55)
    sheet = Image.new("RGBA", (COLUMNS * TILE, ROWS * TILE), (0, 0, 0, 0))
    for row, names in enumerate((GROUND, OVERLAY)):
        for column, name in enumerate(names):
            tile = draw_tile(name, palette, rng)
            for y in range(TILE):
                for x in range(TILE):
                    if tile[y][x] is not None:
                        at = ((column + 1) * TILE + x, row * TILE + y)
                        sheet.putpixel(at, tile[y][x] + (255,))
    TILESET.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(TILESET)


def tile_id(name):
    if name in GROUND:
        return 1 + GROUND.index(name)
    return COLUMNS + 1 + OVERLAY.index(name)


def placed(cell_x, cell_y, name, width):
    tile = tile_id(name)
    return {
        "px": [cell_x * TILE, cell_y * TILE],
        "src": [(tile % COLUMNS) * TILE, (tile // COLUMNS) * TILE],
        "f": 0,
        "t": tile,
        "d": [cell_y * width + cell_x],
        "a": 1,
    }


# The auto-tiling. Grass and dirt are not placed tile by tile: the level's
# "Ground" layer says which cells are which (in LDtk, painted with a brush),
# and these rules choose the tiles. LDtk applies them whenever the layer is
# painted; this script applies them the same way to write the room.
#
# A pattern is the 3x3 block of cells around a cell, a row at a time: 0 for
# any cell, a value for a cell that must hold it, a negative value for a
# cell that must not. A rule that may flip is also tried mirrored, and then
# places its tile mirrored. Rules earlier in the list are drawn on top.
GRASS, DIRT = 1, 2
GROUND_VALUES = [(GRASS, "Grass", "#6f9a3a"), (DIRT, "Dirt", "#8a6a45")]
ANY = 0
RULES = [
    # (pattern, tiles to choose from, flip x, flip y)
    ([ANY, GRASS, ANY, ANY, DIRT, ANY, ANY, ANY, ANY], ["grass_edge_top"], False, True),
    ([ANY, ANY, ANY, GRASS, DIRT, ANY, ANY, ANY, ANY], ["grass_edge_side"], True, False),
    ([GRASS, -GRASS, ANY, -GRASS, DIRT, ANY, ANY, ANY, ANY], ["grass_corner"], True, True),
    ([DIRT], ["dirt_a", "dirt_a", "dirt_b"], False, False),
    ([GRASS], ["grass_a", "grass_a", "grass_b", "grass_c"], False, False),
]
GROUND_LAYER = "Ground"
RULE_GROUP = "Grass over dirt"


def rule_defs(uids):
    """The rules as LDtk stores them."""
    rules = []
    for uid, (pattern, tiles, flip_x, flip_y) in zip(uids, RULES):
        rules.append(
            {
                "uid": uid,
                "active": True,
                "size": 3 if len(pattern) == 9 else 1,
                "tileRectsIds": [[tile_id(name)] for name in tiles],
                "alpha": 1,
                "chance": 1,
                "breakOnMatch": False,
                "pattern": pattern,
                "flipX": flip_x,
                "flipY": flip_y,
                "xModulo": 1,
                "yModulo": 1,
                "xOffset": 0,
                "yOffset": 0,
                "tileXOffset": 0,
                "tileYOffset": 0,
                "tileRandomXMin": 0,
                "tileRandomXMax": 0,
                "tileRandomYMin": 0,
                "tileRandomYMax": 0,
                "checker": "None",
                "tileMode": "Single",
                "pivotX": 0,
                "pivotY": 0,
                "outOfBoundsValue": None,
                "invalidated": False,
                "perlinActive": False,
                "perlinSeed": 1000 + uid,
                "perlinScale": 0.2,
                "perlinOctaves": 2,
            }
        )
    return rules


def apply_rules(grid, width, height, uids, rng):
    """The tiles the rules place for a grid of ground values, bottom first."""

    def value(x, y):
        return grid[y * width + x] if 0 <= x < width and 0 <= y < height else 0

    def matches(pattern, x, y, mirror_x, mirror_y):
        if len(pattern) == 1:
            return value(x, y) == pattern[0]
        for py in range(3):
            for px in range(3):
                want = pattern[py * 3 + px]
                found = value(x + (1 - px if mirror_x else px - 1), y + (1 - py if mirror_y else py - 1))
                if want > 0 and found != want or want < 0 and found == -want:
                    return False
        return True

    tiles = []
    for uid, (pattern, names, flip_x, flip_y) in reversed(list(zip(uids, RULES))):
        for y in range(height):
            for x in range(width):
                for mirror_y in (False, True) if flip_y else (False,):
                    for mirror_x in (False, True) if flip_x else (False,):
                        if not matches(pattern, x, y, mirror_x, mirror_y):
                            continue
                        tile = tile_id(rng.choice(names))
                        tiles.append(
                            {
                                "px": [x * TILE, y * TILE],
                                "src": [(tile % COLUMNS) * TILE, (tile // COLUMNS) * TILE],
                                "f": (1 if mirror_x else 0) | (2 if mirror_y else 0),
                                "t": tile,
                                "d": [uid, y * width + x],
                                "a": 1,
                            }
                        )
    return tiles


def ground_layer(project, tileset_uid):
    """The Ground layer's definition, added once; and its rules' ids."""
    layers = project["defs"]["layers"]
    collision = next(i for i, l in enumerate(layers) if l["identifier"] == "Collision")
    layer = next((l for l in layers if l["identifier"] == GROUND_LAYER), None)
    if layer is None:
        layer = copy.deepcopy(layers[collision])
        layer["uid"] = project["nextUid"]
        project["nextUid"] += 1 + 1 + len(RULES)  # the layer, its group, its rules
        layer["autoRuleGroups"] = []
        layers.insert(collision, layer)  # drawn under the placed tiles
    first = layer["uid"] + 1
    uids = [first + 1 + i for i in range(len(RULES))]
    layer.update(
        identifier=GROUND_LAYER,
        inactiveOpacity=1,
        tilesetDefUid=tileset_uid,
        intGridValues=[
            {"value": v, "identifier": name, "color": colour, "tile": None, "groupUid": 0}
            for v, name, colour in GROUND_VALUES
        ],
        autoRuleGroups=[
            {
                "uid": first,
                "name": RULE_GROUP,
                "color": None,
                "icon": None,
                "active": True,
                "isOptional": False,
                "rules": rule_defs(uids),
                "usesWizard": False,
                "requiredBiomeValues": [],
                "biomeRequirementMode": 0,
            }
        ],
    )
    # Every level has an instance of every layer; the other rooms' are empty.
    for number, level in enumerate(project["levels"]):
        instances = level["layerInstances"]
        if any(i["__identifier"] == GROUND_LAYER for i in instances):
            continue
        at = next(n for n, i in enumerate(instances) if i["__identifier"] == "Collision")
        instance = copy.deepcopy(instances[at])
        instance.update(
            __identifier=GROUND_LAYER,
            iid=f"e00000fe-0000-0000-0000-0000000000{number:02d}",
            layerDefUid=layer["uid"],
            intGridCsv=[0] * len(instance["intGridCsv"]),
            autoLayerTiles=[],
        )
        instances.insert(at, instance)
    for level in project["levels"]:
        for instance in level["layerInstances"]:
            if instance["__identifier"] == GROUND_LAYER:
                instance.update(
                    layerDefUid=layer["uid"],
                    __tilesetDefUid=tileset_uid,
                    __tilesetRelPath=TILESET_REL,
                )
    return uids


# Fields a level carries for the game: which lighting tables it is lit with
# (an id from LIGHTING_TABLE_SETS in src/rendering/lighting_pass.hpp) and
# its ambient light in ramp steps. Null leaves the game's default.
LEVEL_FIELDS = [
    ("lighting", "String", "Lighting tables this level is lit with, e.g. forest-edge. Null for the default."),
    ("ambient", "Int", "Ambient light in ramp steps; negative darkens. Null for the default."),
]
LEVEL_LIGHTING = "forest-edge"
# Ramp steps: the game's default, -4, is dusk under trees. This is a clearing
# at midday, drawn nearly as painted, with a step left for fires to add.
LEVEL_AMBIENT = -1


def level_fields(project, level_name, values):
    """Define the level fields once, and give every level an instance of each."""
    defs = project["defs"]
    template = next(e for e in defs["entities"] if e["identifier"] == "Exit")["fieldDefs"][0]
    for identifier, kind, doc in LEVEL_FIELDS:
        if not any(f["identifier"] == identifier for f in defs["levelFields"]):
            field = copy.deepcopy(template)
            field.update(
                identifier=identifier,
                doc=doc,
                __type=kind,
                type=f"F_{kind}",
                uid=project["nextUid"],
                canBeNull=True,
                editorDisplayMode="Hidden",
            )
            project["nextUid"] += 1
            defs["levelFields"].append(field)
    for level in project["levels"]:
        for identifier, kind, _ in LEVEL_FIELDS:
            uid = next(f["uid"] for f in defs["levelFields"] if f["identifier"] == identifier)
            instance = next(
                (f for f in level["fieldInstances"] if f["__identifier"] == identifier), None
            )
            if instance is None:
                instance = {
                    "__identifier": identifier,
                    "__type": kind,
                    "__value": None,
                    "__tile": None,
                    "defUid": uid,
                    "realEditorValues": [],
                }
                level["fieldInstances"].append(instance)
            if level["identifier"] == level_name:
                value = values.get(identifier)
                instance["__value"] = value
                instance["realEditorValues"] = (
                    [] if value is None else [{"id": f"V_{kind}", "params": [value]}]
                )


def lay_out(rng):
    """The ground tile and, for some cells, the overlay tile of every cell."""
    height, width = len(ROOM), len(ROOM[0])

    def cell(x, y):
        return ROOM[y][x] if 0 <= x < width and 0 <= y < height else "T"

    ground, overlay = {}, {}
    for y in range(height):
        for x in range(width):
            kind = cell(x, y)
            if kind == ".":
                ground[(x, y)] = rng.choice(["grass_a", "grass_a", "grass_b", "grass_c"])
                roll = rng.random()
                near_water = any(
                    cell(x + dx, y + dy) == "~" for dx in (-1, 0, 1) for dy in (-1, 0, 1)
                )
                near_trees = any(
                    cell(x + dx, y + dy) == "T" for dx in (-1, 0, 1) for dy in (-1, 0, 1)
                )
                if near_water and roll < 0.5:
                    overlay[(x, y)] = "tall_grass"
                elif near_trees and roll < 0.25:
                    overlay[(x, y)] = rng.choice(["fern", "leaves"])
                elif roll < 0.10:
                    overlay[(x, y)] = rng.choice(["tuft", "tuft", "pebbles", "tall_grass"])
            elif kind == ",":
                ground[(x, y)] = rng.choice(["dirt_a", "dirt_a", "dirt_b"])
                if rng.random() < 0.08:
                    overlay[(x, y)] = rng.choice(["pebbles", "leaves"])
            elif kind == "s":
                ground[(x, y)] = rng.choice(["stone_a", "stone_a", "stone_b"])
                if rng.random() < 0.06:
                    overlay[(x, y)] = "moss_patch"
            elif kind == "m":
                ground[(x, y)] = "mossy_stone"
            elif kind == "#":
                ground[(x, y)] = "wall_top" if cell(x, y + 1) == "#" else "wall_face"
            elif kind == "~":
                edge = any(cell(x + dx, y + dy) != "~" for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                ground[(x, y)] = rng.choice(["water_a", "water_b"]) if edge else "water_deep"
            elif kind == "T":
                below = cell(x, y + 1)
                if below != "T":
                    ground[(x, y)] = "canopy_edge"
                else:
                    ground[(x, y)] = rng.choice(["canopy_a", "canopy_b"])
            else:
                sys.exit(f"The room has an unknown cell '{kind}' at {x},{y}")
    return ground, overlay


def entity(template, identifier, cell_xy, iid, level, fields=None):
    """A copy of a template entity instance, moved and renamed."""
    made = copy.deepcopy(template)
    px = [cell_xy[0] * TILE + TILE // 2, cell_xy[1] * TILE + TILE // 2]
    made.update(
        __grid=list(cell_xy),
        px=px,
        iid=iid,
        __worldX=level["worldX"] + px[0],
        __worldY=level["worldY"] + px[1],
    )
    assert made["__identifier"] == identifier
    for field in made["fieldInstances"]:
        if fields and field["__identifier"] in fields:
            field["__value"] = fields[field["__identifier"]]
            field["realEditorValues"] = [
                {"id": "V_Int" if isinstance(field["__value"], int) else "V_String",
                 "params": [field["__value"]]}
            ]
    return made


def build_level(project):
    defs = project["defs"]
    height, width = len(ROOM), len(ROOM[0])
    if any(len(row) != width for row in ROOM):
        sys.exit("The room's rows are not all the same length")
    for name, (x, y) in [("PlayerStart", PLAYER_START), ("Exit", EXIT)] + [
        ("EnemySpawn", c) for c in ENEMY_SPAWNS
    ] + [("Fire", c) for c in FIRES]:
        if ROOM[y][x] in SOLID:
            sys.exit(f"{name} at {x},{y} stands on a solid cell")

    # The tileset: added once, then kept in step with the sheet.
    tileset = next((t for t in defs["tilesets"] if t["identifier"] == "Forest_Edge"), None)
    if tileset is None:
        tileset = copy.deepcopy(defs["tilesets"][0])
        tileset["uid"] = project["nextUid"]
        project["nextUid"] += 1
        defs["tilesets"].append(tileset)
    tileset.update(
        identifier="Forest_Edge",
        relPath=TILESET_REL,
        pxWid=COLUMNS * TILE,
        pxHei=ROWS * TILE,
        __cWid=COLUMNS,
        __cHei=ROWS,
    )

    levels = project["levels"]
    template = next(l for l in levels if l["identifier"] == TEMPLATE_LEVEL)
    level = next((l for l in levels if l["identifier"] == LEVEL), None)
    if level is None:
        level = copy.deepcopy(template)
        level["uid"] = project["nextUid"]
        project["nextUid"] += 1
        # Below the first room in the editor's world view, clear of the others
        level.update(worldX=template["worldX"], worldY=template["worldY"] + template["pxHei"] + 64)
        levels.append(level)
    level.update(
        identifier=LEVEL,
        iid="b00000fe-0000-0000-0000-00000000000e",
        pxWid=width * TILE,
        pxHei=height * TILE,
        __neighbours=[],
    )

    rule_uids = ground_layer(project, tileset["uid"])

    rng = random.Random(56)
    ground, overlay = lay_out(rng)
    # Grass and dirt are painted on the Ground layer and tiled by its rules;
    # everything else is placed by hand on the Tiles layer.
    painted = {".": GRASS, ",": DIRT}
    grid = [painted.get(ROOM[y][x], 0) for y in range(height) for x in range(width)]
    ground = {(x, y): tile for (x, y), tile in ground.items() if ROOM[y][x] not in painted}
    auto = apply_rules(grid, width, height, rule_uids, random.Random(57))
    layers = {layer["__identifier"]: layer for layer in level["layerInstances"]}
    for number, layer in enumerate(level["layerInstances"]):
        layer.update(
            iid=f"c00000fe-0000-0000-0000-0000000000{number:02d}",
            levelId=level["uid"],
            __cWid=width,
            __cHei=height,
        )
    for name, tiles in (("Tiles", ground), ("Overlay", overlay)):
        layers[name].update(
            __tilesetDefUid=tileset["uid"],
            __tilesetRelPath=TILESET_REL,
            overrideTilesetUid=tileset["uid"],
            gridTiles=[
                placed(x, y, tile, width)
                for (x, y), tile in sorted(tiles.items(), key=lambda c: (c[0][1], c[0][0]))
            ],
        )
    layers[GROUND_LAYER].update(intGridCsv=grid, autoLayerTiles=auto)
    layers["Collision"]["intGridCsv"] = [
        1 if ROOM[y][x] in SOLID else 0 for y in range(height) for x in range(width)
    ]

    # Entities are copies of the first room's, moved.
    instances = next(
        l for l in template["layerInstances"] if l["__identifier"] == "Entities"
    )["entityInstances"]

    def like(identifier):
        return next(e for e in instances if e["__identifier"] == identifier)

    def iid(number):
        return f"d00000fe-0000-0000-0000-0000000000{number:02d}"

    entities = [entity(like("PlayerStart"), "PlayerStart", PLAYER_START, iid(0), level)]
    for index, cell_xy in enumerate(ENEMY_SPAWNS):
        entities.append(
            entity(like("EnemySpawn"), "EnemySpawn", cell_xy, iid(10 + index), level, {"index": index})
        )
    entities.append(
        entity(like("Exit"), "Exit", EXIT, iid(20), level, {"target_level": TEMPLATE_LEVEL})
    )
    for index, cell_xy in enumerate(FIRES):
        entities.append(entity(like("Fire"), "Fire", cell_xy, iid(30 + index), level))
    layers["Entities"]["entityInstances"] = entities
    level_fields(project, LEVEL, {"lighting": LEVEL_LIGHTING, "ambient": LEVEL_AMBIENT})
    return len(ground), len(overlay), len(entities), len(auto)


def main():
    if "--layout" in sys.argv:
        # For tools/gen_tileset_template.lua: the tiles' names, a row a line
        print(",".join(GROUND))
        print(",".join(OVERLAY))
        return
    if SOURCE.exists():
        # Tiles are being drawn by hand: the sheet is exported from the
        # Aseprite file, and placeholders must not overwrite it.
        print(f"{SOURCE.relative_to(ROOT)} exists, so the tiles are left as exported from it")
    else:
        build_tileset(load_palette())
        print(f"wrote {TILESET.relative_to(ROOT)}: {COLUMNS * ROWS} tile slots of {TILE}px")

    project = json.loads(MAP.read_text(encoding="utf-8"))
    ground, overlay, entities, auto = build_level(project)
    MAP.write_text(json.dumps(project, indent="\t") + "\n", encoding="utf-8")
    print(
        f"{LEVEL}: {auto} tiles placed by rules, {ground} by hand, "
        f"{overlay} overlay tiles, {entities} entities"
    )
    print(f"wrote {MAP.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
