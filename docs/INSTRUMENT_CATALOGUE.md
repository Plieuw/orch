# ORCH instrument catalogue

Status: first complete metadata pass. These are compact preset/profile definitions, not a claim that every instrument already has a distinct acoustic model.

## Catalogue

| Family | Presets |
|---|---|
| Strings (4) | Violin, Viola, Cello, Contrabass |
| Woodwinds (8) | Flute, Piccolo, Oboe, English Horn, Clarinet, Bass Clarinet, Bassoon, Contrabassoon |
| Brass (5) | French Horn, Trumpet, Trombone, Bass Trombone, Tuba |
| Plucked continuo (2) | Harp, Harpsichord |
| Orchestral percussion (13) | Timpani, Concert Snare, Bass Drum, Cymbals, Triangle, Tam-tam, Tambourine, Glockenspiel, Xylophone, Marimba, Vibraphone, Tubular Bells, Woodblock |
| **Total (32)** | |

Pizzicato is an articulation of the string instruments, not a separate instrument preset. It therefore belongs in the articulation/player layer.

## Profile metadata

Every preset currently provides:
- family / DSP routing class;
- default ADSR;
- default stage pan and CC2 initial value;
- approximate playable MIDI range in concert pitch;
- CC2 semantic role: bow energy, air, lip pressure or strike energy.

The MIDI ranges are conservative initial orchestration limits, not definitive instrument treatises. Transposing-instrument notation, alternate tunings and configurable range overrides are not implemented yet. A note outside the profile range is rejected by `orch_preset_note_on()`; it is not silently shifted by an octave.

## Engine behavior in this milestone

- Continuo is a distinct engine family, rather than being incorrectly classified as strings or percussion.
- Harp and harpsichord use a short plucked-family envelope and a low-cost plucked source proxy.
- A zero-sustain continuo note completes its decay and frees its voice, like a one-shot percussion note.
- CC2 role is metadata for the performance/UI layer. The current generic engine still routes CC2 through its legacy breath field; per-family CC2 interpretation is a later integration task.
- All profile tables are static const data. No per-note allocation or additional audio-rate lookup table is introduced by the catalogue.

## Validation

`tests/test_instrument_presets.c` checks the 32-entry count, family totals, profile validity, CC2 roles, range rejection and successful continuo note allocation. Host CI compiles this test together with the engine and preset layer.
