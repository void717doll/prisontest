# grayscale demo credits

- [Gear and mine materials](tools/draw_gear.py) generates 24
  textures from geometry and shaded surfaces. Prestige and enchantments tint the
  classic pickaxe head. the steel handle keeps its original shades.
- [Game lettering](src/ui_lettering.hpp) draws the 6×8 pixel font throughout the game.
  DejaVu Sans covers additional characters.
  [the web font exporter](tools/export_ui_font.py) uses the same glyphs for the website.
- [Block art](tools/generate_block_art.py) draws the mining fracture.
- [Environment art](tools/generate_environment_art.py) draws 21 tiles for
  each of the 17 quarry themes. Trees and hedges share a [32×32 grayscale
  leaf texture](textures/prisontest_leaves.png). Gray 128 gives the theme’s base
  color. Lighter and darker pixels add highlights and shadows.
- The title uses an original stone wordmark made with OpenAI ImageGen,
  based on the v0.1.48 header. The [icon generator](tools/generate_icon.mjs)
  draws the transparent steel gate, brass lock and world globe with Node 22 and ffmpeg.
- OpenAI ImageGen created the lift shaft backdrop and milestone medal.
- block breaks use [breaking rock](https://opengameart.org/content/breaking-rock) by themightyglider (CC0), trimmed, filtered and pitch adjusted.
- other [game sounds](sounds/README.md) are synthesized locally.
- DejaVu Sans and DejaVu Sans Bold retain their [license](fonts/LICENSE-DejaVu.txt).
