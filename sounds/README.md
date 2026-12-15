# game sounds

The [generator](../tools/generate_mining_sounds.py) creates mono 16-bit PCM
clips at 44.1 kHz from filtered noise and pitched tones.

- Mining uses the same soft knock (`pick_3.wav`) and gravel break
  (`shale_1.wav`) on every block.
- Buttons click when pressed. Equipping a crystal or pickaxe part adds a
  short chime.
- Identifying an item plays two notes. Crafting or combining crystals plays
  four rising notes. Dusting scatters them into a descending rattle.
- Feeding a pet plays two crunches and a chirp.

Run `python3 tools/generate_mining_sounds.py` to rebuild the clips or add
`--check` to verify them. Master volume controls all effects.
