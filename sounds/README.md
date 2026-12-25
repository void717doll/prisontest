# game sounds

mining cycles through three pick hits and three rock breaks. rapid breaks play more quietly.
the break clips use [breaking rock](https://opengameart.org/content/breaking-rock)
by themightyglider (CC0). the original rock_break_0.ogg was trimmed to 17–245 ms,
filtered at 95 Hz and 8.5 kHz, faded, attenuated and played at 93%, 100% and 109%
speed. the bundled files are mono 16-bit pcm at 44.1 kHz.

- Buttons click when pressed. Equipping a crystal or pickaxe part adds a
  short chime.
- Identifying an item plays two notes. Crafting or combining crystals plays
  four rising notes. Dusting scatters them into a descending rattle.
- Feeding a pet plays two crunches and a chirp.

Run `python3 tools/generate_mining_sounds.py` to rebuild the synthesized clips (including unused shale samples) or add
`--check` to verify them. the imported rock clips are separate. Master volume controls all effects.
