"""The sound of a jet aeroplane landing (docs/su-24m-fencer-pipeline-plan.md, stage G6): the engines idling
nearer and nearer, the tyres' two chirps at TOUCH seconds, the wheels' rumble, the brakes, all fading as
it stands. Nothing recorded: noise and tones, filtered.

  python make_landing.py OUT.wav     (needs numpy; Blender's python has it)
"""
import sys
import wave

import numpy as np

from make_afterburner import RATE, band

SECONDS = 11.0
TOUCH = 4.0
ROLL = 5.0  # till it stands


def main():
    rng = np.random.default_rng(6)
    n = int(RATE * SECONDS)
    t = np.arange(n) / RATE
    since = t - TOUCH
    speed = np.where(since < 0, 1, np.clip(1 - since / ROLL, 0, 1) ** 1.5)
    middle = rng.standard_normal(n)
    # nearer and nearer, then it only idles
    near = np.clip(t / TOUCH, 0, 1) ** 2.2
    jet = np.where(since < 0, near, 0.35 + 0.65 * np.exp(-np.maximum(0, since) / 0.9))
    whine_pitch = 1500 + 500 * np.clip(1 - np.maximum(0, since) / 3, 0, 1)
    whine = np.sin(2 * np.pi * np.cumsum(whine_pitch) / RATE) + 0.5 * np.sin(2 * np.pi * np.cumsum(whine_pitch * 1.52) / RATE)
    chirp = np.zeros(n)
    for at, loud in ((0.0, 1.0), (0.09, 0.8)):
        u = np.maximum(0, since - at)
        pitch = 1150 * np.exp(-u * 3) + 500
        tone = np.sign(np.sin(2 * np.pi * np.cumsum(pitch) / RATE)) * 0.35 + 0.65 * band(rng.standard_normal(n), 700, 2600, 2.5) * 2.2
        chirp += loud * tone * np.where(since >= at, np.clip(u / 0.006, 0, 1) * np.exp(-u * 13), 0)
    thump = np.where(since >= 0, np.sin(2 * np.pi * 52 * since) * np.exp(-np.maximum(0, since) * 9), 0)
    sides = []
    for _ in range(2):
        own = 0.75 * middle + 0.65 * rng.standard_normal(n)
        roar = band(own, 90, 1100, 1.0) + 0.35 * band(own, 1500, 7000, 1.0)
        wheels = band(own, 35, 260, 1.4) * np.where(since >= 0, speed, 0)
        brakes = band(own, 1800, 3200, 3.0) * np.exp(-((since - 3.6) / 0.75) ** 2) * 0.16
        sides.append(0.62 * roar * jet + 0.05 * whine * jet + 0.55 * wheels + 0.75 * chirp + 0.8 * thump + brakes)
    x = np.stack(sides, 1)
    x *= (np.clip(t / 0.4, 0, 1) * np.clip((SECONDS - t) / 1.8, 0, 1))[:, None]
    x = np.tanh(1.3 * x / np.max(np.abs(x)) * 1.3)
    x *= 0.85 / np.max(np.abs(x))
    with wave.open(sys.argv[1], "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((x * 32767).astype("<i2").tobytes())
    print(sys.argv[1], n, "frames; loudest at", round(float(np.argmax(np.abs(x[:, 0])) / RATE), 2), "s")


if __name__ == "__main__":
    main()
