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
- a compact tone-model selection for pitched instruments (bowed, flute, reed, brass, harp, harpsichord); all percussion presets use the single shared percussion model with three parameters (body, noise and brightness);
- default ADSR;
- default stage pan and CC2 initial value;
- approximate playable MIDI range in concert pitch;
- CC2 semantic role: bow energy, air, lip pressure or strike energy.

The MIDI ranges are conservative initial orchestration limits, not definitive instrument treatises. Transposing-instrument notation, alternate tunings and configurable range overrides are not implemented yet. A note outside the profile range is rejected by `orch_preset_note_on()`; it is not silently shifted by an octave.

## Engine behavior in this milestone

- Continuo is a distinct engine family, rather than being incorrectly classified as strings or percussion.
- Harp and harpsichord have separate low-cost tone models and short plucked-family envelopes.
- Percussion is deliberately simpler: timpani, snare, bass drum, cymbals, triangle, tam-tam, tambourine, mallet instruments and woodblock all use the same `percussion_sample()` DSP function.
- Each percussion preset supplies only three static values: wavetable/body level, optional noise level and noise colour. There are no separate percussion oscillators or per-instrument DSP branches.
- All percussion shares one dual wavetable renderer: a 32-sample tonal body table and a 64-sample deterministic noise table. The body table follows the played pitch; the noise table has its own phase accumulator and is read independently.
- Both layers are read by index without interpolation. The noise table is not generated at runtime: there is no per-sample PRNG and no noise-colour filter in the percussion path.
- Pitched instruments (timpani, glockenspiel, xylophone, marimba, vibraphone, tubular bells and woodblock) set the noise mix to zero. Cymbals, snare, tam-tam, tambourine and triangle mix in the noise table for their less-pitched character.
- The brightness parameter offsets the noise-table read position; body and noise levels control the two layer gains.
- Tone selection and the three percussion values are copied into each active voice, so changing a kit selection does not alter notes already sounding.
- A zero-sustain continuo or percussion note completes its decay and frees its voice.
- CC2 role is metadata for the performance/UI layer. The renderer uses the bounded CC2 value to vary bow/air or instrument attack where applicable.
- All profile tables are static const data. No per-note allocation or additional audio-rate lookup table is introduced. Percussion uses two small shared tables in flash (32 + 64 signed samples). Each active percussion voice performs two indexed reads, fixed phase increments and integer scaling. This trades the per-sample PRNG and filter for a small amount of flash and a second lookup.

## Validation

`tests/test_instrument_presets.c` checks the 32-entry count, family totals, profile validity, CC2 roles, range rejection, shared percussion-model selection and distinct per-kit parameter routing. Host CI compiles this test together with the engine and preset layer.


## MIDI channel 10: ORCH orchestral drum kit

The percussion presets are grouped as one note-mapped kit on MIDI channel 10 (MIDI channel index 9 in the zero-based API). They are not selected as separate melodic parts. A note-on on channel 10 selects the kit piece by MIDI key; velocity is passed through as the strike level. A note on any other channel continues through the selected melodic preset.

| MIDI key | Kit piece |
|---:|---|
| 35–36 | Bass drum |
| 37–38, 40 | Concert snare |
| 41, 43, 45, 47, 48, 50 | Timpani (ORCH uses the GM tom-key positions as a playable timpani range) |
| 49, 51, 57, 59 | Cymbals |
| 52, 55 | Tam-tam |
| 54 | Tambourine |
| 76–77 | Woodblock |
| 80–81 | Triangle |
| 82 | Glockenspiel (ORCH extension) |
| 83 | Xylophone (ORCH extension) |
| 84 | Marimba (ORCH extension) |
| 85 | Vibraphone (ORCH extension) |
| 86 | Tubular bells (ORCH extension) |

Keys 35–81 follow the General MIDI Level 1 percussion key map where those sounds are available. Keys 82–86 are an ORCH extension for pitched orchestral percussion and are not part of the GM1 standard map. Unmapped keys are rejected instead of silently triggering a different instrument.

The firmware-facing adapter is `orch_midi_note_on()`; it accepts a zero-based MIDI channel and routes channel index 9 to `orch_drum_note_on()`. The caller supplies the ORCH part/bus used for the kit. The current repository contains the engine-side adapter and tests; wiring it into the target's actual MIDI receive callback remains an integration step.

## Reusable DSP note

The dual-wavetable body + texture method is documented separately for reuse in other embedded instruments and audio projects: [`DUAL_WAVETABLE_TEXTURE_SYNTHESIS.md`](DUAL_WAVETABLE_TEXTURE_SYNTHESIS.md). It includes the ORCH reference parameters, a portable processing pattern, profile guidance, CPU/flash trade-offs, limitations and a porting checklist.


## Strings: dual lookup bow-contact layer

The string family now uses a second shared 64-sample wavetable in the bowed
voice path. The original pitch-driven triangle/saw blend remains the string
body. The second table is an asymmetric stick/slip bow-contact cycle, read at
the same pitch phase so it reinforces the played note rather than behaving
like an unrelated noise oscillator.

CC2 (bow energy) has two related effects on this lookup:
- shifts the contact-table index across its cycle, changing the harmonic
  balance associated with the bow contact point;
- raises the contact layer's blend from a quiet edge to a more pronounced
  bowed articulation.

This adds one indexed read and integer mix to each active bowed-string sample.
It does not add a second oscillator, filter, allocation, or per-sample PRNG.
Violin, viola, cello and contrabass share this renderer; their existing ranges,
ADSR and pan defaults remain distinct. The change is an expressive synthesis
pass, not yet an acoustically validated model of each instrument.


## Instrument-wide dual scanning

The second lookup is now a shared excitation contour for every pitched family, not a strings-only bow accent. Each active voice keeps an independent scan phase. The same 64-value contour is traversed with family-specific index permutations and pitch-related scan increments:

| Family / model | Scan character |
|---|---|
| Strings / bowed | slower, rounded contact cycle |
| Flute | slow, airy contour |
| Reed | near-pitch, denser edge |
| Brass | faster, stronger lip-edge movement |
| Harp | fast pluck excitation |
| Harpsichord | faster, sharper pluck scan |

CC2 changes scan position and excitation contribution. The first lookup remains the pitched body; the second provides evolving excitation/articulation. This replaces the per-sample PRNG in pitched-instrument rendering with deterministic dual scanning. Percussion retains its own body/noise dual-table path. This is a compact approximation, not a physically complete instrument model; listening and target profiling remain necessary.


## Family-specific dual scanning

All pitched tone models use a second phase scan. The primary phase follows
note pitch; a second 32-bit accumulator reads an immutable family contour.
The former single contour is now split into dedicated string, woodwind, brass
and plucked-continuo tables. Flute and reed use distinct scan strides over the
woodwind contour; harp and harpsichord use different strides over the pluck
contour. CC2 offsets the read position and controls the second layer's mix.

The scan increment is calculated once at note-on and stored in the voice's
existing state footprint by repurposing the previously unused noise-colour
field as an unsigned scan increment. This removes per-sample increment
arithmetic. Percussion retains its separate body/noise dual-table renderer.
The sample loop still selects the contour and maps its index by tone model.

The contours represent bow stick-slip, jet/reed edge, lip/bore pulse and pluck
decay. They are compact excitation shapes, not physical instrument
simulations. Host tests check scan progression and CC2 response for all six
pitched models. FM1 listening, full-range alias checks and target cycle
measurements remain outstanding.


## Articulation as a second-scan performance layer

The dual scan now responds to a per-part articulation state, copied to each
voice at note-on and changeable while notes are held:

- Normal keeps the instrument's family contour.
- Legato slows the second scan slightly and lengthens release.
- Detache shortens release.
- Marcato increases second-scan energy during the attack and adds a stronger
  initial contact edge.
- Tremolo makes a shallow phase-derived offset in the scan index, creating
  moving spectral shimmer without a separate LFO.
- Pizzicato on bowed strings switches the second lookup to the pluck contour,
  accelerates it, and uses a self-decaying envelope.

This uses the same family tables and voice renderer, not separate DSP kernels.
The public setter is orch_engine_set_part_articulation(); sequencer/player
articulation events can map directly to it. Listening is still needed to tune
musical differences and validate the target performance.


## Sequencer and ARP performance coupling

Tonnetz steps now carry per-step articulation beside velocity and gate. The
bounded ARP pattern layer preserves that gesture while changing chord-lane
order, octave path and note gate. Up/down traverses a complete rise-and-return
before moving to the next octave; rotate shifts its starting lane on each
cycle. The ornament layer expresses trills as alternating pitches and maps
legato/tremolo to shared event articulation semantics.

`orch_engine_apply_event()` is the canonical event-to-instrument adapter.
It uses the part's selected preset and applies event articulation to the
individual note, preserving other overlapping notes in the same part.
Velocity also affects the precomputed second-table scan rate and contour
position; CC2 remains the continuous bow/air/lip/strike control. This gives
sequencer accents and ARP dynamics a direct timbral consequence without
adding an oscillator, filter, effect, allocation or sequencer-specific work
to the audio sample loop.

Host tests cover the event bridge and scan-rate response. Actual timbral
quality, full-range aliasing and FM1 CPU use still require target listening
and profiling.
