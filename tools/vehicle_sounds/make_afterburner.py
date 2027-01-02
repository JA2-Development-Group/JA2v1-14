"""The sound of an aeroplane's afterburners lighting (docs/su-24m-fencer-pipeline-plan.md, stage G2):
a thump, a deep roar with a crackle, dying away as it flies off. Nothing recorded: noise, filtered.

  python make_afterburner.py OUT.wav     (needs numpy; Blender's python has it)
"""
import sys
import wave

import numpy as np

RATE = 44100
SECONDS = 15.0


def band(noise, low, high, slope=2.0):
    """noise with only about low-high Hz left"""
    f = np.fft.rfftfreq(len(noise), 1 / RATE)
    f[0] = f[1]
    gain = 1 / (1 + (low / f) ** (2 * slope)) / (1 + (f / high) ** (2 * slope))
    out = np.fft.irfft(np.fft.rfft(noise) * gain, len(noise))
    return out / np.max(np.abs(out))


def main():
    rng = np.random.default_rng(24)
    n = int(RATE * SECONDS)
    t = np.arange(n) / RATE
    sides = []
    middle = rng.standard_normal(n)
    for _ in range(2):
        own = 0.75 * middle + 0.65 * rng.standard_normal(n)
        rumble = band(own, 28, 130)
        roar = band(own, 110, 900, 1.2)
        hiss = band(own, 1200, 6000, 1.0)
        # the crackle of a fast jet: the roar's strongest waves torn open
        tear = np.maximum(0, band(rng.standard_normal(n), 300, 3000, 1.0) - 0.42)
        flutter = 1 + 0.25 * band(rng.standard_normal(n), 2, 9)
        # louder within half a second, full from the first second on, away from the eighth
        rise = np.clip(t / 0.45, 0, 1) ** 1.5 * (0.75 + 0.25 * np.clip(t - 0.4, 0, 1))
        away = np.exp(-np.maximum(0, t - 7.5) / 2.1)
        near = np.exp(-np.maximum(0, t - 6.0) / 1.6)  # high tones are lost first
        body = 1.0 * rumble + 0.8 * roar * (0.4 + 0.6 * near) + (0.16 * hiss + 0.9 * tear) * near
        thump = np.sin(2 * np.pi * (34 * t + 30 * (1 - np.exp(-t * 14)) / 14)) * np.exp(-t * 5.5) * np.clip(t / 0.008, 0, 1)
        sides.append(body * flutter * rise * away + 1.1 * thump)
    x = np.stack(sides, 1)
    x *= np.clip((SECONDS - t) / 0.8, 0, 1)[:, None]
    x = np.tanh(1.5 * x / np.max(np.abs(x)) * 1.4)
    x *= 0.92 / np.max(np.abs(x))
    with wave.open(sys.argv[1], "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((x * 32767).astype("<i2").tobytes())
    print(sys.argv[1], n, "frames, rms", round(float(np.sqrt(np.mean(x[: RATE * 7] ** 2))), 3))


if __name__ == "__main__":
    main()
