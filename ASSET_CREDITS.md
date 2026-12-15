# grayscale demo credits

- [Gear and mine materials](tools/draw_gear.py) generates 24
  textures from geometry and shaded surfaces. The game tints the grayscale
  metal and leaves the wooden pickaxe handle brown.
- [Game lettering](src/ui_lettering.hpp) draws the 6×8 pixel font throughout the game.
  DejaVu Sans covers additional characters.
- [Block art](tools/generate_block_art.py) draws the mining fracture.
- [Environment art](tools/generate_environment_art.py) draws 21 tiles for
  each of the 17 quarry themes. The demo keeps the saved theme IDs and
  palettes. All three tools start with empty grids.
- The title uses the game’s pixel lettering. The [icon generator](tools/generate_icon.mjs)
  draws the silver bars against a blue sky and the world globe with Node 22 and ffmpeg.
- OpenAI ImageGen created the lift shaft backdrop and milestone medal.
- [Mining sounds](sounds/README.md) explains how the six new effects are
  synthesized. No recordings are used in the demo.
- DejaVu Sans and DejaVu Sans Bold retain their [license](fonts/LICENSE-DejaVu.txt).
