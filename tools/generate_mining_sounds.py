"""Synthesize a low stone knock, dry fracture and scatter of gravel."""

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
    samples = [0.0] * int(RATE * ((0.163 if breaking else 0.096) + 0.005 * variant))

    def crumble(start, weight, cutoff, decay):
        # Small band-limited bursts give each fragment a different size.
        offset = round(start * RATE)
        k = 1 - math.exp(-math.tau * cutoff / RATE)
        smooth = body = rumble = 0.0
        for i in range(min(len(samples) - offset, int(decay * RATE * 7))):
            smooth += k * (rng.uniform(-1, 1) - smooth)
            body += k * (smooth - body)
            rumble += 0.017 * (body - rumble)
            envelope = min(1, i / 28) * math.exp(-i / (RATE * decay))
            samples[offset + i] += weight * (body - rumble) * envelope

    crumble(0, 1, 890 + variant * 80, 0.019)
    crumble(0.002, 0.29, 2780, 0.005)
    if breaking:
        crumble(0.009, 0.9, 630, 0.027)
        crumble(0.021, 0.67, 1420, 0.017)
        for i in range(9):
            crumble(
                0.026 + 0.011 * i + rng.uniform(-0.004, 0.004),
                0.34 - i * 0.031,
                rng.uniform(1400, 3650),
                rng.uniform(0.004, 0.01),
            )
    else:
        crumble(0.018, 0.33, 1750, 0.009)
        crumble(0.034, 0.18, 1170, 0.008)
    for i in range(300):
        samples[-1 - i] *= i / 300
    peak = max(map(abs, samples))
    rms = math.sqrt(sum(x * x for x in samples) / len(samples))
    gain = min(11800 / peak, 1040 / rms)
    return struct.pack(f"<{len(samples)}h", *(round(s * gain) for s in samples))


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
