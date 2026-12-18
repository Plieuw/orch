# Sound from recorded instruments

ORCH stays a synthesis engine (no sample playback: the FM-1 has neither the flash nor the RAM for a sampled
orchestra), but its numbers now come from recordings. The Philharmonia Orchestra's free sound samples (violin, viola,
flute, oboe, clarinet, French horn, trumpet, trombone, tuba, orchestral percussion) were measured with
`tools/analyse_samples.py`; only the measurements are kept (`tools/sample_measurements.json`, ~3100 notes and
sounds). No audio from the recordings is part of ORCH.

Measured per sustained note (normal articulation, durations 1 s and longer): the steady-state harmonic amplitudes,
the inharmonic (breath / bow) energy, vibrato depth and rate, attack and release. Per percussion sound: T60,
spectral centroid, flatness and peaks.

## What the engine takes from them

| What | Where | From the measurements |
|---|---|---|
| Wavetables, loud layer | `tools/gen_wavetables.py` → `firmware/src/orch_wavetables.h` | median harmonics of the forte / fortissimo notes nearest each register's design pitch |
| Wavetables, soft layer | same | the same from pianissimo / piano notes |
| Dynamic timbre | `orch_engine.c` `dyn_mix_for()` | a note blends soft → loud by velocity × breath / bow / lip pressure (+ CC74): brass and reeds gain upper harmonics as they get louder (trumpet: harmonic 6 is −47 dB at pp, −19 dB at f) |
| Cello, contrabass, piccolo | `BORROW` | the viola (a fifth / an octave up) and the flute (an octave down): no recordings of their own |
| Bassoon | model | not recorded |
| Vibrato | `vibrato_cents_for()` | violin 21, viola 26, flute 12, oboe 12, trumpet 3 cents; none on clarinet, horn, tuba (measured ~0); strings ~6 Hz, winds ~5 Hz |
| Breath noise | `wind_noise_mix_for()` | flute ~3.6 %, oboe ~1 %, clarinet < 0.1 % of the energy |
| Attack / release | `orch_instrument_preset.c` | 25th percentile of the forte attacks (violin 80 ms, horn 100 ms, clarinet 15 ms ...), measured releases |
| Percussion decays | `percussion_decay_for()`, kit and piece presets | T60: snare 0.28 s, bass drum ~1 s, tambourine 0.45 s, woodblock 0.07 s; cymbal 4.5 s, triangle 6.5 s, tam-tam 12 s ring on through their ADSR |

`tests/test_orch_dynamics.c` checks that soft notes are darker than loud ones and that CC2 moves a sounding note.

Credit: Philharmonia Orchestra sound samples (philharmonia.co.uk). Re-run the analysis on a sample folder with
`tools/analyse_samples.py SAMPLE_ROOT tools/sample_measurements.json`, then `tools/gen_wavetables.py`.
