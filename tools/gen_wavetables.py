#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The WAVE engine's wavetables -> build/gen/felucca_wavetables.h.   Pure Python, no packages.

  tools/gen_wavetables.py OUT.h [--user DIR]

8 tables of 8 frames. Each frame is stored five times, band-limited for higher and higher notes.

Factory tables: made here. Several port the maths of Vital's (github.com/mtytel/vital, GPL-3.0-or-later,
Copyright 2013-2019 Matt Tytel) predefined shapes, wave fold, smear, low-pass and harmonic-stretch morphs.
No Vital preset or factory content is used.

Your own tables: put files in wavetables/ (see wavetables/README.md). N_NAME.ext replaces table N (1..8):
  .vitaltable           a Vital wavetable
  .vital                a Vital preset: its first wavetable (N_NAME@2.vital: the second, @3 the third)
  .wav                  frames of 2048 samples one after another (the usual wavetable WAV)
"""
import array
import base64
import cmath
import json
import math
import random
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sampleio import read_any_wav  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
SIZE = 2048
NTABLES, NFRAMES = 8, 8
MIPS = [(256, 96), (256, 40), (128, 18), (64, 8), (64, 3)]      # (length, top harmonic): eng_wave.c
FRAME_LEN = sum(n for n, _ in MIPS)
PEAK = 30000


# ---- maths

def fft(x, inverse=False):
    n = len(x)
    if n == 1:
        return list(x)
    even, odd = fft(x[0::2], inverse), fft(x[1::2], inverse)
    s = 1 if inverse else -1
    out = [0j] * n
    for k in range(n // 2):
        t = cmath.exp(s * 2j * math.pi * k / n) * odd[k]
        out[k], out[k + n // 2] = even[k] + t, even[k] - t
    return out


def spectrum(frame):
    """harmonics 0..1023 of a 2048-sample cycle"""
    return fft([complex(v) for v in frame])[:SIZE // 2]


def synth(spec, length, top):
    """the cycle of `length` samples holding harmonics 1..top"""
    bins = [0j] * length
    for k in range(1, min(top, len(spec) - 1, length // 2 - 1) + 1):
        bins[k] = spec[k]
        bins[length - k] = spec[k].conjugate()
    return [v.real / SIZE for v in fft(bins, True)]


def peak(x):
    return max(1e-9, max(abs(v) for v in x))


def normalise(x):
    m = sum(x) / len(x)
    x = [v - m for v in x]
    p = peak(x)
    return [v / p for v in x]


def from_spec(spec):
    return normalise(synth(spec + [0j] * (SIZE // 2 - len(spec)), SIZE, SIZE // 2 - 1))


# ---- Vital's predefined shapes (wave_frame.cpp), one cycle in [-1, 1]

def sine():
    return [math.sin(2 * math.pi * i / SIZE) for i in range(SIZE)]


def saturated_sine():
    return normalise([math.tanh(3.0 * v) for v in sine()])


def triangle():
    return [2 * abs(2 * (((i + SIZE // 4) % SIZE) / SIZE) - 1) * -1 + 1 for i in range(SIZE)]


def square():
    return [1.0 if i < SIZE // 2 else -1.0 for i in range(SIZE)]


def pulse(width=0.25):
    return normalise([1.0 if i < SIZE * width else -1.0 for i in range(SIZE)])


def saw():
    return [2 * ((i + SIZE // 2) % SIZE) / SIZE - 1 for i in range(SIZE)]


# ---- Vital's modifiers / spectral morphs

def wave_fold(frame, boost):
    return normalise([math.sin(boost * math.asin(max(-1.0, min(1.0, v)))) for v in frame])


def smear(spec, amount):
    """spectral_morph.h smearMorph: each harmonic leans on the smeared level of those below"""
    out = [0j] * len(spec)
    amp = abs(spec[1]) * (1 - amount)
    out[1] = cmath.rect(amp, cmath.phase(spec[1]))
    for i in range(2, len(spec)):
        a = abs(spec[i])
        amp = a + (amp - a) * amount
        out[i] = cmath.rect(amp, cmath.phase(spec[i]))
        amp *= (i + 0.25) / i
    return out


def low_pass(spec, t):
    cut = 2.0 ** (10 * t) + 1.0
    return [v * max(0.0, min(1.0, cut - k + 1)) for k, v in enumerate(spec)]


def harmonic_scale(spec, shift):
    """spectral_morph.h harmonicScaleMorph: harmonic i moves to (i - 1) * shift + 1"""
    out = [0j] * len(spec)
    for i in range(1, len(spec)):
        to = (i - 1) * shift + 1
        d = int(to)
        if d + 1 >= len(spec):
            break
        out[d] += spec[i] * (1 - (to - d))
        out[d + 1] += spec[i] * (to - d)
    return out


# ---- the factory tables

def lerp(a, b, t):
    return [x + (y - x) * t for x, y in zip(a, b)]


def keyframes(keys, n=NFRAMES):
    """[(position 0..1, cycle)] -> n cycles, interpolated in time as Vital's wave source does"""
    keys = sorted(keys, key=lambda k: k[0])
    out = []
    for f in range(n):
        p = f / (n - 1)
        if p <= keys[0][0]:
            out.append(keys[0][1])
            continue
        for (p0, a), (p1, b) in zip(keys, keys[1:]):
            if p <= p1:
                out.append(lerp(a, b, (p - p0) / max(1e-9, p1 - p0)))
                break
        else:
            out.append(keys[-1][1])
    return out


def factory():
    steps = [f / (NFRAMES - 1) for f in range(NFRAMES)]
    shapes = [sine(), saturated_sine(), triangle(), square(), pulse(), saw()]
    sp_saw, sp_square = spectrum(saw()), spectrum(square())

    def formants(f1, f2, f3):
        spec = [0j] * 96
        for k in range(1, 96):
            hz = k * 110.0
            env = sum(g * math.exp(-((hz - f) / bw) ** 2)
                      for f, bw, g in ((f1, 140, 1.0), (f2, 200, 0.6), (f3, 300, 0.35)))
            spec[k] = -1j * (env + 0.02) / k ** 0.35
        return from_spec(spec)

    vowels = [(730, 1090, 2440), (570, 840, 2410), (300, 870, 2240), (270, 2290, 3010),
              (390, 1990, 2550), (530, 1840, 2480), (660, 1720, 2410), (730, 1090, 2440)]

    def digi(seed):
        rnd = random.Random(seed)
        spec = [0j] * 64
        for k in range(1, 64):
            spec[k] = -1j * rnd.random() ** 3 / k ** 0.6
        spec[1] = -1j
        return from_spec(spec)

    return [
        ("SHAPES", keyframes([(i / (len(shapes) - 1), s) for i, s in enumerate(shapes)])),
        ("SMEAR", [from_spec(smear(sp_saw, 0.99 * t)) for t in steps]),
        ("FOLD", [wave_fold(sine(), 1.0 + 6.0 * t) for t in steps]),
        ("LOWPASS", [from_spec(low_pass(sp_saw, 0.05 + 0.75 * t)) for t in steps]),
        ("STRETCH", [from_spec(harmonic_scale(sp_square, 1.0 + 2.0 * t)) for t in steps]),
        ("PULSES", [pulse(0.5 - 0.46 * t) for t in steps]),
        ("VOWELS", [formants(*v) for v in vowels]),
        ("DIGITAL", [digi(100 + i) for i in range(NFRAMES)]),
    ]


# ---- your files

def b64floats(s):
    a = array.array("f")
    a.frombytes(base64.b64decode(s))
    if sys.byteorder == "big":
        a.byteswap()
    return list(a)


def resample_cycle(x):
    n = len(x)
    out = []
    for i in range(SIZE):
        p = i * n / SIZE
        k = int(p)
        out.append(x[k] + (x[(k + 1) % n] - x[k]) * (p - k))
    return out


def line_cycle(line):
    """a Vital 'Line Source' keyframe (line_generator.cpp): points x, y (y = 0 at the top), a power per segment"""
    pts = line["points"]
    xy = [(pts[i], pts[i + 1]) for i in range(0, 2 * line["num_points"], 2)]
    powers, smooth = line.get("powers", []), line.get("smooth", False)
    out = []
    for i in range(SIZE):
        x = i / SIZE
        y = xy[-1][1]
        for k in range(len(xy) - 1):
            (x0, y0), (x1, y1) = xy[k], xy[k + 1]
            if x0 <= x <= x1 and x1 > x0:
                t = (x - x0) / (x1 - x0)
                if smooth:
                    t = 0.5 - 0.5 * math.cos(math.pi * t)
                pw = powers[k] if k < len(powers) else 0.0
                if abs(pw) > 0.01:
                    t = math.expm1(pw * t) / math.expm1(pw)
                y = y0 + (y1 - y0) * t
                break
        out.append(1.0 - 2.0 * y)
    return out


def vital_table(obj, path):
    """a Vital wavetable object (the .vitaltable file, or one of a preset's settings.wavetables)"""
    comps = [c for g in obj.get("groups", []) for c in g.get("components", [])]
    sources = [c for c in comps if c.get("type") in ("Wave Source", "Line Source", "Audio File Source")]
    if not sources:
        raise SystemExit(f"{path.name}: no wave, line or audio source in this wavetable")
    skipped = sorted({c.get("type", "?") for c in comps if c not in sources[:1]})
    if skipped:
        print(f"wavetables: {path.name}: only the first source is read; ignored: {', '.join(skipped)}")
    src = sources[0]
    if src["type"] == "Audio File Source":
        a = array.array("h")
        a.frombytes(base64.b64decode(src["audio_file"]))
        if sys.byteorder == "big":
            a.byteswap()
        w = max(32, int(src.get("window_size", SIZE)))
        x = [v / 32768.0 for v in a]
        count = max(1, len(x) // w)
        pick = [round(f * (count - 1) / (NFRAMES - 1)) for f in range(NFRAMES)]
        return [resample_cycle(x[p * w:(p + 1) * w]) for p in pick]
    keys = []
    for kf in src.get("keyframes", []):
        cyc = b64floats(kf["wave_data"]) if src["type"] == "Wave Source" else line_cycle(kf["line"])
        if len(cyc) != SIZE:
            raise SystemExit(f"{path.name}: a frame of {len(cyc)} samples, expected {SIZE}")
        keys.append((min(1.0, kf.get("position", 0) / 256.0), cyc))
    if not keys:
        raise SystemExit(f"{path.name}: no keyframes")
    return keyframes(keys)


def load_user(path, which):
    ext = path.suffix.lower()
    if ext == ".wav":
        _, x = read_any_wav(path)
        count = len(x) // SIZE
        if not count:
            return [resample_cycle(x)] * NFRAMES            # one single cycle
        pick = [round(f * (count - 1) / (NFRAMES - 1)) for f in range(NFRAMES)]
        return [list(x[p * SIZE:(p + 1) * SIZE]) for p in pick]
    obj = json.loads(path.read_text(encoding="utf-8"))
    if ext == ".vital":
        tables = obj.get("settings", {}).get("wavetables", [])
        if which >= len(tables):
            raise SystemExit(f"{path.name}: it has {len(tables)} wavetables, not {which + 1}")
        obj = tables[which]
    return vital_table(obj, path)


def user_tables(tables, folder):
    for path in sorted(folder.iterdir()) if folder.is_dir() else []:
        if path.suffix.lower() not in (".vitaltable", ".vital", ".wav"):
            continue
        m = re.fullmatch(r"([1-8])_([^@]+)(?:@([1-3]))?", path.stem)
        if not m:
            raise SystemExit(f"wavetables/{path.name}: name it N_NAME{path.suffix} with N 1..8 (the table it replaces)")
        slot, which = int(m[1]) - 1, int(m[3] or 1) - 1
        name = re.sub(r"[^A-Z0-9 +-]", "", m[2].upper().replace("_", " "))[:7].strip() or f"USER {slot + 1}"
        tables[slot] = (name, load_user(path, which))
        print(f"wavetables: table {slot + 1} = {name} (from {path.name})")


# ---- output

def encode(frame):
    """one 2048-sample cycle -> the five band-limited copies, int16"""
    spec = spectrum(frame)
    levels = [synth(spec, n, top) for n, top in MIPS]
    g = PEAK / max(peak(v) for v in levels)
    return [int(round(v * g)) for lv in levels for v in lv]


def main(argv):
    out = Path(argv[1])
    folder = Path(argv[argv.index("--user") + 1]) if "--user" in argv else ROOT / "wavetables"
    tables = factory()
    user_tables(tables, folder)
    assert len(tables) == NTABLES
    lines = ["/* generated by tools/gen_wavetables.py */", "#pragma once", "#include <stdint.h>",
             f"#define WT_COUNT {NTABLES}u", f"#define WT_FRAMES {NFRAMES}u", f"#define WT_MIPS {len(MIPS)}u",
             f"#define WT_FRAME_LEN {FRAME_LEN}u",
             "static const char *const WT_NAMES[] = {" + ", ".join(f'"{n}"' for n, _ in tables) + "};",
             f"static const int16_t WT_DATA[{NTABLES}][{NFRAMES}][{FRAME_LEN}] = {{"]
    for name, frames in tables:
        lines.append("  { /* " + name + " */")
        for f in frames:
            d = encode(f)
            assert len(d) == FRAME_LEN
            lines.append("    {" + ",".join(map(str, d)) + "},")
        lines.append("  },")
    lines.append("};")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n")
    print(f"wavetables: {NTABLES} tables x {NFRAMES} frames, {NTABLES * NFRAMES * FRAME_LEN * 2} B -> {out.name}")


if __name__ == "__main__":
    main(sys.argv)
