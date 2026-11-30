-- Replace colours in an Aseprite file, after its palette has changed. Run by
-- `just recolor-forest-edge`.
--
--   aseprite -b FILE --script-param map=MAP [--script-param palette=GPL] \
--            --script tools/recolor_aseprite.lua
--
-- MAP is what `pigment remap` prints: a line for each colour to replace,
-- "#old #new ramp". Other lines are ignored. Every pixel of an old colour
-- becomes the new one, in every tile of every tileset and in every drawn
-- cel; transparency is kept. With a palette, the file's palette is replaced
-- by it. The file is saved in place.

local spr = app.activeSprite
local map_path = app.params["map"]
if not spr or not map_path then
  error("usage: see the top of tools/recolor_aseprite.lua")
end
if spr.colorMode ~= ColorMode.RGB then
  error(spr.filename .. " is not an RGB file")
end

local pc = app.pixelColor
local function rgb_key(r, g, b)
  return r * 65536 + g * 256 + b
end

local moves, count = {}, 0
for line in io.lines(map_path) do
  local from, to = string.match(line, "^#(%x%x%x%x%x%x) #(%x%x%x%x%x%x)")
  if from then
    local f, t = tonumber(from, 16), tonumber(to, 16)
    moves[f] = { (t >> 16) & 255, (t >> 8) & 255, t & 255 }
    count = count + 1
  end
end

local changed = 0
local function recolor(image)
  local copy = image:clone()
  local touched = false
  for it in copy:pixels() do
    local value = it()
    local alpha = pc.rgbaA(value)
    if alpha > 0 then
      local to = moves[rgb_key(pc.rgbaR(value), pc.rgbaG(value), pc.rgbaB(value))]
      if to then
        it(pc.rgba(to[1], to[2], to[3], alpha))
        changed = changed + 1
        touched = true
      end
    end
  end
  return touched and copy or nil
end

if count > 0 then
  for _, tileset in ipairs(spr.tilesets) do
    for index = 1, #tileset - 1 do
      local tile = tileset:tile(index)
      local image = recolor(tile.image)
      if image then
        tile.image = image
      end
    end
  end
  for _, cel in ipairs(spr.cels) do
    if not cel.layer.isTilemap then
      local image = recolor(cel.image)
      if image then
        cel.image = image
      end
    end
  end
end

if app.params["palette"] then
  spr:setPalette(Palette { fromFile = app.params["palette"] })
end
spr:saveAs(spr.filename)
print(string.format("%s: %d pixels recoloured, %d colours in the list", spr.filename, changed, count))
