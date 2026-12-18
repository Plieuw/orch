#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Measure orchestral sample sets (the Philharmonia Orchestra's free sample library layout:
instrument_Note_duration_dynamic_articulation.mp3) into the numbers ORCH's tables are built from.

  tools/analyse_samples.py SAMPLE_ROOT tools/sample_measurements.json

Per melodic note (sustained, normal articulation): f0, the harmonic amplitudes (dB re the note's RMS) of a steady
window, the inharmonic (breath / bow noise) level, vibrato depth (cents) and rate, attack (10 -> 90 %) and release
(70 -> 10 % at the end) times. Per percussion sound: T60 decay, spectral centroid, flatness (how noise-like) and the
strongest spectral peaks. Only these numbers are kept: no audio from the samples goes into ORCH.
Needs ffmpeg and numpy.
"""
import json, math, os, re, subprocess, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np

FS = 44100
PC = {"C": 0, "Cs": 1, "D": 2, "Ds": 3, "E": 4, "F": 5, "Fs": 6, "G": 7, "Gs": 8, "A": 9, "As": 10, "B": 11}
NOTE = re.compile(r"^(?P<inst>[a-z-]+)_(?P<pc>[A-G]s?)(?P<oct>\d)_(?P<dur>[^_]+)_(?P<dyn>[^_]+)_(?P<art>.+)\.mp3$")
SUSTAIN = {"1", "15", "long", "very-long"}
NORMAL = {"normal", "arco-normal"}


def decode(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-ac", "1", "-ar", str(FS), "-f", "f32le", "-"],
                         capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)


def envelope(x, hop=220):
    n = len(x) // hop
    return np.sqrt(np.mean(x[:n * hop].reshape(n, hop) ** 2, axis=1) + 1e-12), hop


def peak_near(mag, freqs, f, tol):
    i0, i1 = np.searchsorted(freqs, f * (1 - tol)), np.searchsorted(freqs, f * (1 + tol))
    if i1 <= i0:
        return 0.0, f
    k = i0 + int(np.argmax(mag[i0:i1]))
    return float(mag[k]), float(freqs[k])


def melodic(path, midi):
    x = decode(path)
    env, hop = envelope(x)
    if env.max() < 1e-4:
        return None
    pk = env.max()
    on = int(np.argmax(env > 0.1 * pk))
    a90 = on + int(np.argmax(env[on:] > 0.9 * pk))
    attack = (a90 - on) * hop / FS
    above = np.nonzero(env > 0.5 * pk)[0]
    last = above[-1] if len(above) else on
    tail = env[last:]
    rel_i = int(np.argmax(tail < 0.1 * pk)) if np.any(tail < 0.1 * pk) else len(tail)
    release = rel_i * hop / FS
    s0 = (on + max(int(0.12 * FS / hop), (last - on) // 4)) * hop
    s1 = min(last * hop, s0 + int(0.7 * FS))
    if s1 - s0 < int(0.15 * FS):
        return None
    seg = x[s0:s1]
    rms = math.sqrt(float(np.mean(seg ** 2))) + 1e-12
    f0 = 440.0 * 2 ** ((midi - 69) / 12)
    nfft = 1 << int(math.ceil(math.log2(len(seg) * 4)))
    w = np.hanning(len(seg))
    mag = np.abs(np.fft.rfft(seg * w, nfft)) / (np.sum(w) / 2)
    freqs = np.fft.rfftfreq(nfft, 1 / FS)
    a1, f1 = peak_near(mag, freqs, f0, 0.04)
    if a1 > 0:
        f0 = f1
    harm, hmask = [], np.zeros_like(mag, dtype=bool)
    for h in range(1, 41):
        f = h * f0
        if f > 18000:
            break
        a, _ = peak_near(mag, freqs, f, 0.012)
        harm.append(round(20 * math.log10(a / rms + 1e-9), 2))
        hmask[np.searchsorted(freqs, f * 0.985):np.searchsorted(freqs, f * 1.015)] = True
    band = freqs < 8000
    tot = float(np.sum(mag[band] ** 2)) + 1e-18
    noise = float(np.sum(mag[band & ~hmask] ** 2)) / tot
    # vibrato: the fundamental's peak, frame by frame (46 ms frames, 11.6 ms hop)
    cents = []
    fl, hp = 2048, 512
    win = np.hanning(fl)
    for i in range(s0, s1 - fl, hp):
        m = np.abs(np.fft.rfft(x[i:i + fl] * win, 8192))
        fr = np.fft.rfftfreq(8192, 1 / FS)
        hh = 2 if f0 < 200 else 1                   # (low notes: the second harmonic is the cleaner peak)
        a, f = peak_near(m, fr, hh * f0, 0.04)
        if a > 0:
            cents.append(1200 * math.log2(f / (hh * f0)))
    vib_depth = vib_rate = 0.0
    if len(cents) > 20:
        c = np.array(cents)
        c = c - np.convolve(c, np.ones(15) / 15, mode="same")
        c = c[7:-7]
        vib_depth = float(np.sqrt(2) * np.std(c))
        zc = np.sum(np.diff(np.sign(c)) != 0)
        vib_rate = float(zc / 2 / (len(c) * hp / FS))
    return dict(midi=midi, f0=round(f0, 2), harm=harm, noise=round(noise, 5), attack=round(attack, 4),
                release=round(release, 4), vib_cents=round(vib_depth, 2), vib_hz=round(vib_rate, 2),
                rms=round(rms, 5))


def percussion(path):
    x = decode(path)
    env, hop = envelope(x)
    pk = env.max()
    on = int(np.argmax(env > 0.1 * pk))
    p = on + int(np.argmax(env[on:]))
    db = 20 * np.log10(env[p:] / pk + 1e-9)
    below = np.nonzero(db < -40)[0]
    t40 = (below[0] if len(below) else len(db)) * hop / FS
    seg = x[on * hop:on * hop + int(0.25 * FS)]
    if len(seg) < 1024:
        seg = np.pad(seg, (0, 1024 - len(seg)))
    mag = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 1 << 15))
    fr = np.fft.rfftfreq(1 << 15, 1 / FS)
    pw = mag ** 2
    centroid = float(np.sum(fr * pw) / (np.sum(pw) + 1e-18))
    sel = (fr > 30) & (fr < 16000)
    flat = float(np.exp(np.mean(np.log(pw[sel] + 1e-18))) / (np.mean(pw[sel]) + 1e-18))
    peaks = []
    m = mag.copy()
    m[fr < 30] = 0
    for _ in range(6):
        k = int(np.argmax(m))
        if m[k] <= 0:
            break
        peaks.append([round(float(fr[k]), 1), round(20 * math.log10(m[k] / mag.max() + 1e-9), 1)])
        m[max(0, k - 40):k + 40] = 0
    return dict(t60=round(t40 * 1.5, 3), centroid=round(centroid, 1), flatness=round(flat, 4), peaks=peaks,
                attack_ms=round((p - on) * hop / FS * 1000, 1))


def job(args):
    kind, path, meta = args
    try:
        r = melodic(path, meta["midi"]) if kind == "m" else percussion(path)
    except Exception as e:                           # (a broken file: skipped, reported)
        return dict(error=str(e), file=os.path.basename(path))
    if r:
        r.update(meta)
        r["file"] = os.path.basename(path)
    return r


def main():
    root, out = sys.argv[1], sys.argv[2]
    jobs, seen = [], set()
    for dirpath, _, files in os.walk(root):
        for f in sorted(files):
            if f in seen or not f.endswith(".mp3"):
                continue
            seen.add(f)                              # (the same set uploaded twice counts once)
            p = os.path.join(dirpath, f)
            m = NOTE.match(f)
            if m and m["dur"] in SUSTAIN and m["art"] in NORMAL:
                midi = 12 * (int(m["oct"]) + 1) + PC[m["pc"]]
                jobs.append(("m", p, dict(inst=m["inst"], dyn=m["dyn"], dur=m["dur"])))
                jobs[-1][2]["midi"] = midi
            elif "percussion" in dirpath:
                jobs.append(("p", p, dict(inst=os.path.basename(dirpath), name=f)))
    with ProcessPoolExecutor() as ex:
        res = [r for r in ex.map(job, jobs, chunksize=8) if r]
    errs = [r for r in res if "error" in r]
    res = [r for r in res if "error" not in r]
    json.dump(dict(source="Philharmonia Orchestra sound samples (measurements only, no audio)",
                   notes=[r for r in res if "harm" in r], percussion=[r for r in res if "t60" in r]),
              open(out, "w"), separators=(",", ":"))
    print(f"{len(res)} measured, {len(errs)} skipped -> {out}")


if __name__ == "__main__":
    main()
