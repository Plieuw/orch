# ORCH instrument catalogue

34 presets on the canonical `fm1-integration` engine. IDs 0–18 are unchanged; the
full-catalogue additions from `feature/full-instrument-catalogue` (PR #4) are appended
as IDs 19–32 so existing scenes, tests and lane bindings keep their meaning.

| Family | Presets |
|---|---|
| Strings (5) | Violin, Viola, Cello, Contrabass, Pizzicato Strings |
| Woodwinds (8) | Flute, Piccolo, Oboe, English Horn, Clarinet, Bass Clarinet, Bassoon, Contrabassoon |
| Brass (5) | French Horn, Trumpet, Trombone, Bass Trombone, Tuba |
| Percussion body renderer (16) | Timpani, Concert Snare, Bass Drum, Suspended Cymbal, Triangle, Tam-tam, Tambourine, Woodblock, Glockenspiel, Xylophone, Marimba, Vibraphone, Tubular Bells, Harp, Harpsichord, Orchestral Kit |

## How the additions are built

- English Horn, Bass Clarinet, Contrabassoon and Bass Trombone reuse the oboe,
  clarinet, bassoon and trombone wavetable profiles with their own register, envelope,
  pan, CC2 default and phrase table. No new DSP path.
- Mallets, bells, tam-tam, tambourine, woodblock, harp and harpsichord are new
  model profiles on the existing percussion renderer: one 32-sample body table
  (static const, 64 bytes each) plus the shared noise table where useful.
- Long-ringing bodies (tam-tam, glockenspiel, marimba, vibraphone, tubular bells,
  harp, harpsichord) use `ORCH_EXCITATION_SUSTAIN`: the per-sample excitation decay is
  skipped and the preset's ADSR decay alone shapes the tail. This is cheaper than the
  normal percussion path, not more expensive.
- As for all percussion-family voices, NOTE_OFF does not cut the tail (one-shot).
  Harp and harpsichord are therefore played as plucked one-shots; melodic routing is
  decided by event source, so they work as normal orchestra parts, in SEQ and in ARP.

## MIDI channel 10 kit

`orch_drum_map_find()` maps channel-10 keys to kit pieces (GM positions where the
sound exists; 82–86 are ORCH extensions). Unmapped keys are rejected.

| Key | Piece |
|---:|---|
| 35–36 | Bass drum |
| 37, 38, 40 | Concert snare |
| 41, 43, 45, 47, 48, 50 | Timpani |
| 49, 51, 57, 59 | Suspended cymbal |
| 52, 55 | Tam-tam |
| 54 | Tambourine |
| 76–77 | Woodblock |
| 80–81 | Triangle |
| 82 / 83 / 84 / 85 / 86 | Glockenspiel / Xylophone / Marimba / Vibraphone / Tubular bells |

`tests/test_orch_catalogue.c` checks every preset (valid register, model profile,
phrase table, audible output), the ringing/short tails, register rejection and the kit.

### Orchestral Kit preset

`ORCH_PRESET_ORCHESTRAL_KIT` (ID 33) puts the whole kit on one part: the engine's
kit mode (`orch_engine_set_part_kit`) picks the body per NOTE_ON from the key
(`orch_engine_kit_profile`, kept equal to `orch_drum_map_find` by the test). The
percussion tables' GM hi-hat keys (42/44/46) play the tambourine body and 39 the
woodblock. Unmapped keys are rejected before a voice slot is touched.
