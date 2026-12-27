#!/usr/bin/env python3
"""Makes the five wavetables for the folder "wavetable" of OLXR2+boris.

    python3 make_wavetables.py [folder]

16 bit mono WAV, 2048 samples per cycle. The LXR stores 512 points of each cycle (1 KB). Rules for all of them:
- no harmonic above 240: more would fold back when 2048 samples become 512
- each harmonic is a sine that starts at 0, with the same sign in all cycles of a file: neighbouring cycles can be mixed
  without losing anything, and a note starts without a click (hard sync and dirt keep their own phases)
Needs numpy.
"""
import sys, wave
from pathlib import Path
import numpy as np

SIZE = 2048
TOP = 240
K = np.arange(1, TOP + 1)
SINES = np.sin(2 * np.pi * np.outer(K, np.arange(SIZE) + 0.5) / SIZE)


def limit(x):
    """drops the harmonics above TOP, softly from 150 on, and DC"""
    f = np.fft.rfft(x)
    k = np.arange(len(f))
    f *= np.where(k <= 150, 1, np.where(k <= TOP, np.cos(np.pi / 2 * (k - 150) / (TOP + 1 - 150)) ** 2, 0))
    f[0] = 0
    f = f[:SIZE // 2 + 1] * SIZE / len(x)
    f[-1] = 0
    return np.fft.irfft(f, SIZE)


def level(cycles):
    """equally loud: bright cycles seem louder than dull ones with the same energy"""
    out = []
    for x in cycles:
        amps = np.abs(np.fft.rfft(x))[1:TOP + 1] * 2 / SIZE
        loud = np.sqrt(np.sum((amps * K ** 0.25) ** 2) / 2)
        out.append(x * 0.42 / loud)
    out = np.array(out)
    return out * min(1, 0.94 / np.abs(out).max())


def from_harmonics(amps, tries=3000):
    """amps[cycle][harmonic]; chooses the signs so that the peaks stay low"""
    amps = np.array(amps)
    amps /= np.sqrt(np.sum(amps ** 2, axis=1))[:, None]
    rng = np.random.default_rng(2)
    used = np.flatnonzero(amps.max(axis=0) > 1e-3)
    used = used[used > 0]
    wave_ = amps @ SINES
    best = np.sum(np.abs(wave_).max(axis=1) ** 4)
    sign = np.ones(TOP)
    for _ in range(tries if len(used) else 0):
        k = rng.choice(used)
        new = wave_ - 2 * np.outer(amps[:, k] * sign[k], SINES[k])
        peak = np.sum(np.abs(new).max(axis=1) ** 4)
        if peak < best:
            best, wave_ = peak, new
            sign[k] = -sign[k]
    return (amps * sign) @ SINES


def vowels(num=33):
    """u - o - a - e - i, right at A2 (110 Hz): the formants move with the note"""
    formants = np.array([           # Hz
        [300, 700, 2300, 3200, 4200],   # u
        [420, 800, 2450, 3250, 4200],   # o
        [750, 1250, 2600, 3400, 4300],  # a
        [400, 2050, 2700, 3500, 4400],  # e
        [270, 2300, 3050, 3700, 4500]]) # i
    width = np.array([70, 80, 120, 170, 220])
    f = 110. * K
    amps = []
    for x in np.linspace(0, 4, num):
        i = min(int(x), 3)
        t = x - i
        t = t * t * (3 - 2 * t)         # rests a little on each vowel
        form = np.exp((1 - t) * np.log(formants[i]) + t * np.log(formants[i + 1]))
        a = f ** -0.7                   # voice, brighter than a real one
        for c, w in zip(form, width):
            a = a * c * c / np.hypot(c * c - f * f, f * w)
        a[f > 7000] = 0
        amps.append(a)
    return from_harmonics(amps)


def organ():
    """one more drawbar per cycle: 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1', then overdrive. 16' is the sub octave of the LXR"""
    bars = [(1, 1), (2, .9), (3, .8), (4, .75), (5, .5), (6, .5), (8, .6)]
    amps = np.zeros((len(bars), TOP))
    for i in range(len(bars)):
        for k, a in bars[:i + 1]:
            amps[i, k - 1] = a
    x = list(from_harmonics(amps, 0))
    full = x[-1] / np.abs(x[-1]).max()
    for drive in (2.5, 6):
        x.append(limit(np.tanh(drive * full + 0.2)))
    return x


def hard_sync(num=41):
    """a saw that is restarted by the note, from its own pitch to 5 times as high. Some of the plain saw keeps the pitch
    where the ratio is a whole number"""
    fine = 32 * SIZE
    p = (np.arange(fine) + 0.5) / fine
    saw = lambda r: 2 * ((r * p + 0.5) % 1) - 1
    return [limit(saw(r) + 0.5 * saw(1)) for r in np.linspace(1, 5, num)]


def glass(num=17):
    """few harmonics far apart: those of a glass bar, then more and higher ones like metal"""
    bar = [(1, 1), (4, .7), (11, .5), (21, .4), (35, .3), (53, .2)]
    metal = [(1, .6), (5, .55), (7, .4), (13, .6), (17, .45), (23, .5), (31, .45), (37, .35), (47, .35), (59, .3), (71, .22), (89, .18)]
    amps = []
    for m in np.linspace(0, 1, num):
        a = np.zeros(TOP)
        top = 3 * (120 / 3) ** min(1, 1.6 * m)      # opens up
        for part, share in ((bar, np.cos(np.pi / 2 * max(0, 2 * m - 1))), (metal, np.sin(np.pi / 2 * max(0, 2 * m - 1)))):
            for k, x in part:
                a[k - 1] += share * x / (1 + (k / top) ** 2)
        amps.append(a)
    return from_harmonics(amps)


def dirt(num=25):
    """a sine with fewer and fewer steps and bits, from the middle on with flipped bits"""
    fine = 16 * SIZE
    p = (np.arange(fine) + 0.5) / fine
    out = []
    for q in np.linspace(0, 1, num):
        steps = round(40 * (11 / 40) ** q)
        held = (np.floor(p * steps) + 0.5) / steps
        x = np.sin(2 * np.pi * held) * (1 + 0.6 * q)
        x = np.where(np.abs(x) > 1, np.sign(x) * 2 - x, x)      # folds back
        flip = int(round(max(0, q - 0.4) / 0.6 * 0x6d))
        v = np.round(x * 127).astype(int)
        v = np.sign(v) * (np.abs(v) ^ flip)
        grid = 127 / (2 ** (4.5 - 2.1 * q))
        out.append(limit((np.floor(v / grid) + 0.5) * grid / 127.))     # never silent
    return out


def main():
    folder = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    folder.mkdir(parents=True, exist_ok=True)
    for name, make in (("01-VOWEL", vowels), ("02-ORGAN", organ), ("03-HSYNC", hard_sync), ("04-GLASS", glass), ("05-DIRT", dirt)):
        x = level(make())
        with wave.open(str(folder / (name + ".WAV")), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(44100)
            w.writeframes(np.round(x * 32767).astype("<i2").tobytes())
        rms = np.sqrt((x ** 2).mean(axis=1))
        like = [np.dot(a, b) / np.sqrt(np.dot(a, a) * np.dot(b, b)) for a, b in zip(x, x[1:])]
        print(f"{name}: {len(x)} cycles, peak {np.abs(x).max():.2f}, rms {rms.min():.2f}-{rms.max():.2f}, start {np.abs(x[:, 0]).max():.2f}, neighbours alike {min(like):.2f}")


if __name__ == "__main__":
    main()
