-- Make a blank Aseprite file the size of the game's screen, for painting a
-- mockup of an area before cutting it into tiles. Run by
-- `just forest-edge-mockup`.
--
--   aseprite -b --script-param palette=GPL --script-param out=FILE.aseprite \
--            [--script-param fill=RRGGBB] \
--            --script tools/gen_mockup.lua
--
-- The canvas is 480x272: the 480x270 screen rounded up to whole 16px tiles,
-- which is the size of a room. The grid is set to 16px (View > Show > Grid)
-- and the palette is the area's. Paint on the three layers as one picture;
-- nothing here is exported to the game.

local palette_path = app.params["palette"]
local out = app.params["out"]
if not (palette_path and out) then
  error("usage: see the top of tools/gen_mockup.lua")
end

local spr = Sprite(480, 272, ColorMode.RGB)
spr:setPalette(Palette { fromFile = palette_path })
spr.gridBounds = Rectangle(0, 0, 16, 16)
spr.layers[1].name = "ground"
-- Start on a flat ground color, so the lighting has something to act on
-- from the first look in the game. "fill" is a color like 6f9a3a.
local fill = app.params["fill"]
if fill and #fill == 6 then
  local v = tonumber(fill, 16)
  local image = Image(spr.width, spr.height, ColorMode.RGB)
  image:clear(app.pixelColor.rgba((v >> 16) & 255, (v >> 8) & 255, v & 255, 255))
  spr.cels[1].image = image
end
spr:newLayer().name = "walls and trees"
spr:newLayer().name = "decoration"
app.activeLayer = spr.layers[1]
spr:saveAs(out)
print("wrote " .. out)
