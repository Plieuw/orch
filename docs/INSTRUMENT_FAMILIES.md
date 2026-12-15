# Instrument families

ORCH now exposes 38 first-pass instrument profiles across five families. The profiles are data-driven and fixed in flash: each profile supplies a small harmonic balance, attack/decay/sustain/release response, transient-noise level and approximate playable MIDI range. All instruments share the same phase accumulator, sine table, four-partial additive renderer and optional deterministic transient-noise path.

This is deliberately a CPU-conscious first pass. The profiles are timbral sketches, not recordings, full physical models or a claim of finished acoustic realism. Later work should add selective excitation models only where the sound benefits enough to justify the cost.

## Catalogue

| Family | Instruments |
|---|---|
| Bowed strings | Violin, viola, cello, contrabass |
| Woodwinds | Piccolo, flute, alto flute, oboe, English horn, E-flat clarinet, clarinet, bass clarinet, bassoon, contrabassoon |
| Brass | Trumpet, cornet, flugelhorn, French horn, trombone, bass trombone, euphonium, tuba |
| Plucked / keyboard | Harp, piano, celesta, organ |
| Tuned / orchestral percussion | Timpani, glockenspiel, xylophone, marimba, vibraphone, tubular bells, triangle, cymbals, snare drum, bass drum, tam-tam, woodblock |

## Instrument behavior

- **Strings:** slower attacks, sustained envelopes, modest bow-like transient noise and register-specific lane limits. Future bow pressure, bow position, vibrato and legato transitions should be control-rate player parameters.
- **Woodwinds:** softer flute spectra, brighter double-reed profiles and odd-partial emphasis for clarinets. Future breath/reed excitation and tongued attacks should remain selective.
- **Brass:** stronger upper partials and sustained envelopes. Future lip excitation, breath pressure and mute states should be modeled only on active voices.
- **Harp / piano / celesta:** fast attacks and shorter decay/sustain settings with bright partial balances. Piano and harp still need key-strike/pluck transient refinements.
- **Organ:** fast stable onset and high sustain, distinct from struck keyboard profiles.
- **Percussion:** short pitched resonant profiles for timpani and mallet instruments; deterministic decaying noise mixed with partials for snare, cymbals, triangle and tam-tam. These are currently simplified pitched/noise hybrids, not multi-mode membrane or plate models.

## Approximate playable ranges

The engine exposes a practical low/high MIDI range for every profile. These are orchestration constraints, not immutable physical limits; tuning systems, instrument variants and advanced techniques may extend them. Tonnetz lanes are constrained to the selected part's range while preserving user-selected lane roles.

## Allocation and CPU policy

- Profile data is shared in flash; no per-note heap allocation.
- One shared sine table and phase engine serves all instrument families.
- Four partials maximum per voice; upper partials are skipped above their Nyquist limits.
- Transient noise is enabled only for profiles that need it and uses per-voice deterministic state.
- Instrument attack/decay/release values are loaded from profile data rather than switching on instrument identity inside the audio loop.
- The conductor and orchestration decisions run at control/event rate; audio-rate DSP only renders active voices.
- Voice count, sample deadlines and RAM must still be measured on the actual FM1. No hardware polyphony or CPU claim is made from host tests.

## Validation boundary

Host tests verify catalogue size, representative ranges, nonzero output for pitched and noise-rich profiles, note ownership and release behavior. Physical listening, spectral comparison, CPU profiling, RAM measurement and DMA deadline validation remain required.
