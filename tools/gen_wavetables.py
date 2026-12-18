#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ORCH melodic wavetables: a source-filter model per instrument and register.

  harmonic amplitude  A(h) = source(h) * body(h * f0) * register_tilt
  source              bowed: 1/h (sawtooth-like, Helmholtz motion); reed (clarinet): odd harmonics with weak
                      evens in the low register; double reed / brass: 1/h^a with a formant-dominated spectrum;
                      flute: steep 1/h^2.6 air-jet source
  body                sum of log-frequency resonances (body / bore / bell formants) plus a floor
  band limit          every harmonic of the table stays below 19 kHz for the highest note the table plays
  phases              Schroeder phases: low crest factor, so each table is loud for its peak
  level               every table normalised to the same RMS, so register cross-fades do not jump

One 128-sample cycle per table (the engine reads it with linear interpolation). Low / mid / high register tables
per instrument: low < MIDI 52, mid 52..79, high >= 80 (the engine cross-fades 44..51 and 72..79).
  tools/gen_wavetables.py firmware/src/orch_wavetables.h
"""
import math, sys

N = 128
FS = 44100.0
TARGET_RMS = 10500.0
PEAK_MAX = 31000.0


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)


def body(f, formants, floor):
    """formants: (centre Hz, gain, width in octaves)"""
    g = floor
    for fc, a, w in formants:
        d = math.log2(max(f, 1.0) / fc) / w
        g += a * math.exp(-0.5 * d * d)
    return g


# instrument: source, formants, floor, high roll-off (Hz, octaves), playable range, register representative pitches
# (the pitch each register table is designed at), vibrato is in the engine.
INSTR = {
    # bowed strings: saw source, body resonances (air, main wood, bridge hill) and the dip between them
    "string_violin": dict(src=("saw", 1.0), form=[(290, 1.2, 0.35), (470, 1.4, 0.4), (2800, 1.3, 0.7)],
                          floor=0.35, roll=(5000, 1.2), rng=(55, 96), reg=(50, 67, 86)),
    "string_viola": dict(src=("saw", 1.0), form=[(230, 1.2, 0.35), (380, 1.3, 0.4), (2000, 1.0, 0.7)],
                         floor=0.35, roll=(4200, 1.2), rng=(48, 84), reg=(50, 62, 80)),
    "string_cello": dict(src=("saw", 1.0), form=[(110, 1.0, 0.4), (220, 1.3, 0.4), (600, 0.9, 0.6), (1500, 0.6, 0.7)],
                         floor=0.3, roll=(3500, 1.1), rng=(36, 76), reg=(42, 60, 76)),
    "string_bass": dict(src=("saw", 1.05), form=[(70, 1.1, 0.5), (130, 1.2, 0.5), (420, 0.8, 0.7)],
                        floor=0.25, roll=(2200, 1.0), rng=(28, 67), reg=(36, 56, 70)),
    # flutes: almost pure, a little second harmonic and air
    "wind_flute": dict(src=("pow", 2.4, 0.0), form=[(800, 0.6, 1.2)], floor=0.6, roll=(3500, 0.9),
                       rng=(60, 96), reg=(58, 72, 88), h2=0.45),
    "wind_piccolo": dict(src=("pow", 2.9, 0.0), form=[(1600, 0.4, 1.0)], floor=0.7, roll=(5000, 0.8),
                         rng=(72, 108), reg=(70, 80, 96), h2=0.3),
    # double reeds: weak fundamental, nasal formants
    "wind_oboe": dict(src=("pow", 0.7, 0.0), form=[(1100, 2.0, 0.45), (2900, 0.9, 0.5)], floor=0.15,
                      roll=(6000, 1.0), rng=(52, 91), reg=(50, 68, 86)),
    "wind_bassoon": dict(src=("pow", 0.8, 0.0), form=[(470, 2.0, 0.45), (1150, 1.0, 0.45), (2600, 0.3, 0.5)],
                         floor=0.15, roll=(4000, 1.0), rng=(22, 76), reg=(40, 58, 74)),
    # clarinet: cylindrical bore, odd harmonics low, evens appear higher up
    "wind_clarinet": dict(src=("odd", 1.0), form=[(1500, 0.8, 0.6), (3000, 0.5, 0.6)], floor=0.5,
                          roll=(5000, 1.0), rng=(34, 91), reg=(46, 66, 84)),
    # brass: rich source, one main formant, bright upper bell
    "brass_horn": dict(src=("pow", 1.0, 0.0), form=[(420, 1.8, 0.6), (1100, 0.5, 0.6)], floor=0.2,
                       roll=(1800, 0.9), rng=(41, 82), reg=(46, 62, 78)),
    "brass_trumpet": dict(src=("pow", 0.6, 0.0), form=[(1300, 1.8, 0.7), (2800, 0.8, 0.5)], floor=0.25,
                          roll=(5000, 1.1), rng=(55, 88), reg=(58, 70, 84)),
    "brass_trombone": dict(src=("pow", 0.75, 0.0), form=[(550, 1.8, 0.6), (1300, 0.8, 0.6)], floor=0.2,
                           roll=(3000, 1.0), rng=(34, 77), reg=(44, 60, 74)),
    "brass_tuba": dict(src=("pow", 1.1, 0.0), form=[(230, 1.8, 0.6), (600, 0.5, 0.6)], floor=0.15,
                       roll=(1200, 0.9), rng=(28, 65), reg=(34, 50, 64)),
}
REG_TOP = (51, 79, 127)          # highest MIDI note each register table plays (incl. the cross-fade zones)


def amplitudes(p, reg_i):
    f0 = hz(p["reg"][reg_i])
    top = min(REG_TOP[reg_i], p["rng"][1] + 4)
    hmax = max(1, min(N // 4, int(19000.0 / hz(top))))   # (<= N/4: linear-interpolation images stay >= 20 dB down)
    kind = p["src"][0]
    amps = []
    for h in range(1, hmax + 1):
        if kind == "saw":
            s = 1.0 / h ** p["src"][1]
        elif kind == "pow":
            s = 1.0 / h ** p["src"][1]
        elif kind == "odd":
            even = (0.08, 0.2, 0.4)[reg_i]          # the bore's evens grow in the clarion / altissimo
            s = (1.0 if h % 2 else even) / h ** p["src"][1]
        if "h2" in p and h == 2:
            s = p["h2"]
        f = h * f0
        g = body(f, p["form"], p["floor"])
        rc, ro = p["roll"]
        if f > rc:
            g *= 2 ** (-((math.log2(f / rc)) / ro) ** 2 * 1.5)
        amps.append(s * g)
    return amps


def synth(amps):
    n = len(amps)
    ph = [math.pi * k * (k + 1) / n for k in range(n)]          # Schroeder phases
    x = [sum(a * math.sin(2 * math.pi * (k + 1) * i / N + ph[k]) for k, a in enumerate(amps)) for i in range(N)]
    rms = math.sqrt(sum(v * v for v in x) / N)
    g = TARGET_RMS / rms
    peak = max(abs(v) for v in x) * g
    if peak > PEAK_MAX:
        g *= PEAK_MAX / peak
    return [int(round(v * g)) for v in x]


def pluck():
    """pizzicato: a plucked string's spectrum (1/h^1.6, a node near 1/7 of the length), one table"""
    amps = [abs(math.sin(math.pi * h / 7.0)) / h ** 1.6 + 0.02 / h for h in range(1, 13)]
    return synth(amps)


def c_table(name, v):
    rows = ",\n    ".join(",".join(f"{s}" for s in v[i:i + 8]) for i in range(0, N, 8))
    return f"static const int16_t {name}[ORCH_WT_LEN] = {{\n    {rows}\n}};\n"


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "firmware/src/orch_wavetables.h"
    names = {"string_violin": "s_string_violin", "string_viola": "s_string_viola", "string_cello": "s_string_cello",
             "string_bass": "s_string_bass", "wind_flute": "s_wind_flute", "wind_piccolo": "s_wind_piccolo",
             "wind_oboe": "s_wind_reed", "wind_bassoon": "s_wind_bassoon", "wind_clarinet": "s_wind_clarinet",
             "brass_horn": "s_brass_horn", "brass_trumpet": "s_brass_trumpet",
             "brass_trombone": "s_brass_trombone", "brass_tuba": "s_brass_tuba"}
    low_high = {"wind_oboe": "s_wind_oboe"}
    s = ["/* SPDX-License-Identifier: GPL-3.0-only */",
         "/* Generated by tools/gen_wavetables.py: do not edit. Source-filter model per instrument and register,",
         " * band-limited per register, Schroeder phases, equal RMS. See the script for the model. */",
         "#ifndef ORCH_WAVETABLES_H", "#define ORCH_WAVETABLES_H", "#include <stdint.h>",
         f"#define ORCH_WT_LEN {N}u", ""]
    for key, p in INSTR.items():
        mid = names[key]
        base = low_high.get(key, mid)
        for reg_i, suffix in enumerate(("_low", "", "_high")):
            nm = (base + suffix) if suffix else mid
            s.append(f"/* {key} {('low', 'mid', 'high')[reg_i]}: designed at MIDI {p['reg'][reg_i]}, "
                     f"{len(amplitudes(p, reg_i))} harmonics */")
            s.append(c_table(nm, synth(amplitudes(p, reg_i))))
    s.append("/* pizzicato */")
    s.append(c_table("s_plucked_string", pluck()))
    s.append("#endif")
    open(out, "w").write("\n".join(s) + "\n")


if __name__ == "__main__":
    main()
