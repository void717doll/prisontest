# grayscale demo credits

- retro artwork in `textures/retro` comes from prisontest 0.1.36 (468077e).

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
- the [icon generator](tools/generate_icon.mjs)
  draws the transparent steel gate, brass lock and world globe with Node 22 and ffmpeg.
- block breaks use [breaking rock](https://opengameart.org/content/breaking-rock) by themightyglider (CC0), trimmed, filtered and pitch adjusted.
- retro uses the original v0.1.48 pickaxe and six mining samples. the crack recordings by
  [Benboncan](https://freesound.org/people/Benboncan/sounds/71823/) and stone impacts by
  [Erdie](https://freesound.org/people/Erdie/sounds/41579/) are licensed under
  [cc by 3.0](https://creativecommons.org/licenses/by/3.0/). the original oggs were decoded
  to mono 44.1 khz pcm wav without other changes.
- other [game sounds](sounds/README.md) are synthesized locally.
- DejaVu Sans and DejaVu Sans Bold retain their [license](fonts/LICENSE-DejaVu.txt).
