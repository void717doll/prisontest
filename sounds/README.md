# mining sounds

`pick_1.wav` through `pick_3.wav` combine a short pick contact with a
quieter metallic ring. `shale_1.wav` through `shale_3.wav` add a low impact
and a scatter of small fragments when a block breaks.

[The generator](../tools/generate_mining_sounds.py) uses seeded noise and
damped oscillators. Each clip is mono 16-bit PCM at 44.1 kHz.
Run `python3 tools/generate_mining_sounds.py` to regenerate the clips or
add `--check` to verify them.
