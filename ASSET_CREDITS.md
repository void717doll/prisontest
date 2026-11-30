# asset credits

the mine blocks, mining cracks and quarry surroundings are original prisontest
pixel art drawn from the included source patterns:

- [block art](tools/generate_block_art.py) draws `prisontest_stone.png`,
  `prisontest_ore.png`, `prisontest_void.png` and `mining_crack.png` at 16×16 pixels.
- [environment art](tools/generate_environment_art.py) draws all 17 sheets in
  `textures/environment/`. each has 21 tiles at 32×32 pixels for stone, timber,
  paths, lamps, foliage, flowers and banners.

the patterns, palettes and drawing operations start from blank images. neither
generator copies or recolours external images. the renderer builds the boss
meshes and colours directly. [game assets](docs/ASSETS.md) explains regeneration.

this replacement covers block and environment art. other item and interface
artwork carried over from the prisontest reference is unchanged.

the bundled DejaVu fonts retain their [license](fonts/LICENSE-DejaVu.txt).
the three `stone_break_*.wav` sounds are original procedural effects made by
[the included generator](tools/generate_mining_sounds.py), using no recordings
or third-party samples. [Sound notes](sounds/README.md) describe them.
the native port restores the reference mining samples by Benboncan and Erdie
(CC BY 3.0), decoded from OGG to PCM WAV. [source credits and conversion notes](sounds/prison/README.md)
are included with those assets.
activation, equipment and identification sounds were carried over from the
prisontest reference; their licensing is unchanged. this is not a completed
audio or dependency license audit.

meshes are built by the game's renderer. prisontest remains the gameplay and
balance reference. no new license is assigned to third-party assets here.
