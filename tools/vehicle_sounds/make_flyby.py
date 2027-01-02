"""The sound of a fast aeroplane low overhead (docs/su-24m-fencer-pipeline-plan.md, stage G5): a hiss that
swells, the roar as it is there, its afterburners as it goes, each as loud and as high as its way past the
listener makes it. Nothing recorded: noise, filtered as in make_afterburner.py.

  python make_flyby.py OUT.wav     (needs numpy; Blender's python has it)
"""
import sys
import wave

import numpy as np

from make_afterburner import RATE, band

SECONDS = 9.0
OVERHEAD = 2.7      # vehicles.json "soundPeak"
BURNS = OVERHEAD - 1.0  # the afterburners light, about as its weapon leaves
SPEED = 210.0       # metres a second
HEIGHT = 170.0
SOUND = 340.0


def main():
    rng = np.random.default_rng(29)
    n = int(RATE * SECONDS)
    t = np.arange(n) / RATE
    # heard at t is what it gave off at u, at SPEED * u along its way: t = u + distance / SOUND
    u = np.linspace(-14, SECONDS + 2, 400000)
    distance = np.hypot(SPEED * u, HEIGHT)
    heard = u + distance / SOUND
    loud = 1 / distance
    shift = OVERHEAD - heard[np.argmax(loud)]
    at = np.interp(t, heard + shift, u)
    away = np.interp(at, u, distance)
    m = int(RATE * (at[-1] - at[0])) + RATE
    place = (at - at[0]) * RATE

    burn = np.clip((t - BURNS) / 0.5, 0, 1) ** 1.5
    behind = 1 / (1 + np.exp(-SPEED * at / 60))  # a jet is loudest from behind
    middle = rng.standard_normal(m)
    sides = []
    for _ in range(2):
        own = 0.8 * middle + 0.6 * rng.standard_normal(m)
        def flown(x):
            return np.interp(place, np.arange(m), x)
        rumble = flown(band(own, 28, 130))
        roar = flown(band(own, 110, 1000, 1.2))
        hiss = flown(band(own, 1400, 7000, 1.0))
        tear = flown(np.maximum(0, band(rng.standard_normal(m), 300, 3000, 1.0) - 0.42))
        near = np.exp(-away / 700)  # the air takes the high tones first
        body = (0.35 + 0.9 * behind) * (0.7 * roar + 0.4 * rumble) + 0.35 * hiss * near * (1.3 - 0.6 * behind)
        body += burn * (0.9 * rumble + 0.5 * roar + 1.0 * tear * near)
        sides.append(body * (HEIGHT / away) ** 0.9)
    x = np.stack(sides, 1)
    x *= (np.clip(t / 0.3, 0, 1) * np.clip((SECONDS - t) / 2.0, 0, 1))[:, None]
    x = np.tanh(2.0 * x / np.max(np.abs(x)))
    x *= 0.92 / np.max(np.abs(x))
    with wave.open(sys.argv[1], "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((x * 32767).astype("<i2").tobytes())
    for i in range(int(SECONDS * 2)):
        print(i / 2, round(float(np.sqrt(np.mean(x[i * RATE // 2:(i + 1) * RATE // 2] ** 2))), 3))


if __name__ == "__main__":
    main()
