"""Synthesize mining, menu and item effects."""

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
    return pcm(samples, 1040)


def pcm(samples, target):
    for i in range(300):
        samples[-1 - i] *= i / 300
    peak = max(map(abs, samples))
    rms = math.sqrt(sum(x * x for x in samples) / len(samples))
    gain = min(11800 / peak, target / rms)
    return struct.pack(f"<{len(samples)}h", *(round(s * gain) for s in samples))


def effect(name, duration, notes):
    samples = [0.0] * int(RATE * duration)
    rng = random.Random(name)

    def note(start, pitch, decay, level, bend=0, grain=0):
        offset = round(start * RATE)
        smooth = 0
        for i in range(len(samples) - offset):
            t = i / RATE
            env = min(1, t * 500) * math.exp(-t / decay)
            phase = math.tau * (pitch * t + bend * (1 - math.exp(-40 * t)) / 40)
            tone = math.sin(phase) + 0.17 * math.sin(2.01 * phase)
            smooth += 0.42 * (rng.uniform(-1, 1) - smooth)
            samples[offset + i] += level * env * (tone + grain * smooth)

    for parameters in notes:
        note(*parameters)
    return pcm(samples, 710 if name == "button" else 1020)


def clips():
    for family in ("pick", "shale"):
        for i in range(3):
            yield f"{family}_{i + 1}", render(family == "shale", i)
    # Notes specify start, pitch, decay, level and optional pitch bend and noise.
    effects = {
        "button": (0.076, [(0, 320, 0.011, 1, 290, 0.6), (0.018, 235, 0.009, 0.55)]),
        "equip": (
            0.42,
            [
                (0, 175, 0.024, 1, 180, 0.74),
                (0.018, 659, 0.062, 0.55),
                (0.074, 988, 0.081, 0.42),
            ],
        ),
        "feed": (
            0.37,
            [
                (0, 156, 0.018, 1, 165, 4),
                (0.022, 264, 0.012, 0.55, 78, 5),
                (0.103, 156, 0.018, 1, 165, 4),
                (0.125, 264, 0.012, 0.55, 78, 5),
                (0.19, 487, 0.038, 0.4, -233),
            ],
        ),
        "dust": (
            0.30,
            [(i * 0.012, 2150 - i * 95, 0.021, 1 - i / 20, -140, 3) for i in range(16)],
        ),
        "craft": (
            0.52,
            [
                (0.052 * i, pitch, 0.079, 0.6)
                for i, pitch in enumerate((523, 659, 784, 1046))
            ],
        ),
        "identify": (0.33, [(0, 880, 0.048, 0.65, -250), (0.066, 1175, 0.061, 0.5)]),
    }
    for name, (seconds, notes) in effects.items():
        yield name, effect(name, seconds, notes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for name, samples in clips():
        path = ROOT / f"{name}.wav"
        buf = BytesIO()
        with wave.open(buf, "wb") as clip:
            clip.setparams((1, 2, RATE, 0, "NONE", ""))
            clip.writeframes(samples)
        if args.check:
            if path.read_bytes() != buf.getvalue():
                raise SystemExit(f"Outdated clip: {path}")
        else:
            path.write_bytes(buf.getvalue())


if __name__ == "__main__":
    main()
