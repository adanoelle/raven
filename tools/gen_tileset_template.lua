-- Build an Aseprite tileset file from a sheet of placeholder tiles, to be
-- drawn over. Run by `just forest-edge-template`.
--
--   aseprite -b --script-param sheet=PNG --script-param palette=GPL \
--            --script-param ground=a,b,c --script-param overlay=d,e \
--            --script-param out=FILE.aseprite --script tools/gen_tileset_template.lua
--
-- The sheet has one row of 16px tiles per layer, the first slot of each row
-- empty (the layout tools/export_tileset.sh writes). The file made here has:
--
--   ground, overlay   Tilemap layers, one per row of the sheet, holding the
--                     sheet's tiles in the sheet's order. Redraw a tile and
--                     every place it is used changes. Keep the tiles in this
--                     order: the game's rooms refer to them by number.
--   The canvas        Each tile once along the top, with a named slice
--                     around it (View > Show > Slices), then a patch of
--                     ground laid with the tiles, to judge how they repeat.
--   The palette       The area's palette. Draw with these colours only:
--                     the lighting finds a pixel's material from its colour.
--
-- tools/export_tileset.sh turns the file back into the sheet.

local sheet_path = app.params["sheet"]
local palette_path = app.params["palette"]
local out = app.params["out"]
if not (sheet_path and palette_path and out and app.params["ground"]) then
  error("usage: see the top of tools/gen_tileset_template.lua")
end

local function names_of(text)
  local names = {}
  for name in string.gmatch(text or "", "[^,]+") do
    names[#names + 1] = name
  end
  return names
end

local TILE = 16
local rows = {
  { layer = "ground", names = names_of(app.params["ground"]) },
  { layer = "overlay", names = names_of(app.params["overlay"]) },
}

local sheet = Image { fromFile = sheet_path }
if not sheet then
  error("cannot read " .. sheet_path)
end

-- The canvas: a strip with each tile once (a gap between tiles and between
-- rows), then the patch.
local PATCH_W, PATCH_H = 16, 9
local widest = math.max(#rows[1].names, #rows[2].names)
local cells_w = math.max(widest * 2 + 1, PATCH_W + 2)
local strip_h = #rows * 2 + 1
local cells_h = strip_h + PATCH_H + 1

local spr = Sprite(cells_w * TILE, cells_h * TILE, ColorMode.RGB)
spr:setPalette(Palette { fromFile = palette_path })
spr.gridBounds = Rectangle(0, 0, TILE, TILE)
local first_layer = spr.layers[1]

-- The patch, as rows of ground tiles: g grass, d dirt, s stone, m mossy
-- stone, W wall top, F wall face, w water, c canopy, e canopy edge.
local patch = {
  "ccccccccccccgggg",
  "ceeeeeeeeeecgggg",
  "cggggdggWWWWWggg",
  "cgwwgdggWsmsFggg",
  "cgwwgdddFsssgggg",
  "cggggdggWmssWggg",
  "cgggggggFFgFFggg",
  "cggggggggdgggggg",
  "eggggggggdgggggg",
}
local kinds = {
  g = { "grass_a", "grass_a", "grass_b", "grass_c" },
  d = { "dirt_a", "dirt_b" },
  s = { "stone_a", "stone_b" },
  m = { "mossy_stone" },
  W = { "wall_top" },
  F = { "wall_face" },
  w = { "water_a", "water_b", "water_deep" },
  c = { "canopy_a", "canopy_b" },
  e = { "canopy_edge" },
}
-- Overlay tiles on the patch: {column, row, name}, columns and rows from 0.
local scatter = {
  { 3, 2, "tall_grass" }, { 4, 5, "tall_grass" }, { 6, 3, "tuft" },
  { 13, 1, "fern" }, { 14, 4, "pebbles" }, { 12, 7, "leaves" },
  { 10, 4, "moss_patch" }, { 2, 7, "tuft" }, { 7, 8, "pebbles" },
}

local seed = 7
local function pick(list)
  seed = (seed * 1103515245 + 12345) % 2147483648
  return list[(seed // 65536) % #list + 1]
end

for row, def in ipairs(rows) do
  app.command.NewLayer { tilemap = true, name = def.layer }
  local layer = app.activeLayer
  layer.name = def.layer
  local tileset = layer.tileset
  local index_of = {}
  for i, name in ipairs(def.names) do
    local image = Image(TILE, TILE, ColorMode.RGB)
    image:drawImage(sheet, Point(-i * TILE, -(row - 1) * TILE))
    local tile = spr:newTile(tileset)
    tile.image = image
    index_of[name] = tile.index
  end

  local map = Image(ImageSpec { width = cells_w, height = cells_h, colorMode = ColorMode.TILEMAP })
  for i, name in ipairs(def.names) do
    local cx, cy = (i - 1) * 2 + 1, (row - 1) * 2 + 1
    map:drawPixel(cx, cy, index_of[name])
    local slice = spr:newSlice(Rectangle(cx * TILE, cy * TILE, TILE, TILE))
    slice.name = name
  end
  if row == 1 then
    for y, line in ipairs(patch) do
      for x = 1, #line do
        local list = kinds[string.sub(line, x, x)]
        local index = list and index_of[pick(list)]
        if index then
          map:drawPixel(x, strip_h + y - 1, index)
        end
      end
    end
  else
    for _, item in ipairs(scatter) do
      local index = index_of[item[3]]
      if index then
        map:drawPixel(item[1] + 1, strip_h + item[2], index)
      end
    end
  end
  spr:newCel(layer, 1, map, Point(0, 0))
end

spr:deleteLayer(first_layer)
spr:saveAs(out)
print(string.format("wrote %s: %dx%d, %d ground and %d overlay tiles",
  out, spr.width, spr.height, #rows[1].names, #rows[2].names))
