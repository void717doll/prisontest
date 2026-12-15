"""Render original pick contacts and collapsing shale from short resonances."""

import argparse
import math
import random
import struct
import wave
from io import BytesIO
from pathlib import Path

RATE = 44100
ROOT = Path(__file__).resolve().parents[1] / "sounds"


def render(breaking, variant):
    rng = random.Random(8017 + 107 * variant + breaking)
    pitch = (1.0, 1.08, 0.93)[variant]
    samples = [0.0] * int(RATE * ((0.244 if breaking else 0.156) + 0.006 * variant))

    def impact(start, weight, frequency, decay, grit):
        # Couple a short noisy scrape to two resonances of the same fragment.
        offset = round(start * RATE)
        filtered = previous = 0.0
        for i in range(min(len(samples) - offset, int(decay * RATE * 8))):
            age = i / RATE
            phase = math.tau * frequency * pitch * age
            ring = math.sin(phase) + 0.38 * math.sin(phase * 1.69)
            previous += 0.035 * (filtered - previous)
            filtered += 0.41 * (rng.uniform(-1, 1) - filtered)
            pulse = (filtered - previous) * grit + ring * math.exp(-age / 0.009)
            samples[i + offset] += (
                weight * min(1, i / 38) * math.exp(-age / decay) * pulse
            )

    if breaking:
        impact(0, 0.85, 177, 0.027, 2.2)
        impact(0.012, 0.49, 295, 0.022, 2.9)
        for i in range(12):
            impact(
                0.018 + i * rng.uniform(0.007, 0.016),
                rng.uniform(0.07, 0.29),
                rng.uniform(435, 1180),
                rng.uniform(0.004, 0.012),
                2.4,
            )
    else:
        impact(0, 0.86, 309, 0.019, 1.8)
        impact(0.002, 0.29, 1186, 0.018, 0.32)
        impact(0.013, 0.22, 507, 0.01, 2.8)
        impact(0.038, 0.12, 791, 0.013, 1.5)
    for i in range(300):
        samples[-1 - i] *= i / 300
    peak = max(map(abs, samples))
    return struct.pack(f"<{len(samples)}h", *(round(s * 14500 / peak) for s in samples))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for sound in ("pick", "shale"):
        for i in range(3):
            path = ROOT / f"{sound}_{i + 1}.wav"
            buf = BytesIO()
            with wave.open(buf, "wb") as clip:
                clip.setparams((1, 2, RATE, 0, "NONE", ""))
                clip.writeframes(render(sound == "shale", i))
            if args.check:
                if path.read_bytes() != buf.getvalue():
                    raise SystemExit(f"Outdated clip: {path}")
            else:
                path.write_bytes(buf.getvalue())


if __name__ == "__main__":
    main()
