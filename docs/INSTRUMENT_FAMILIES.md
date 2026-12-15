# Instrument families

ORCH uses a shared event scheduler, voice allocator, fixed-point oscillator core and shared stereo room. Each instrument is a profile over that shared engine, with its own excitation, spectrum, register behavior, envelope and articulation model.

## Bowed strings

- Violin: upper register, bow pressure/speed, legato, détaché, spiccato, tremolo and harmonics.
- Viola: darker middle register, slower bow response and distinct formant balance.
- Cello: broad sustained register, bow contact and expressive portamento.
- Contrabass: low-register response, slower articulation and controlled transient energy.

The first pass exposes all four as separate instrument IDs and distinct harmonic profiles. It is not yet a physical bow model. Future work adds shared bow/excitation curves with per-player state, rather than a full expensive waveguide per voice.

## Woodwinds

- Piccolo and flute: air-noise component, breath onset, register-dependent partials.
- Oboe: reed excitation and strong spectral core.
- Clarinet and bass clarinet: register-dependent odd/even harmonic balance.
- Bassoon and contrabassoon: reed excitation, lower-register response and breath phrasing.

## Brass

- Trumpet: bright lip excitation, tongued attacks and upper partial emphasis.
- French horn: softer onset and rounded spectral balance.
- Trombone and bass trombone: broader low-mid spectrum and slide/legato transitions.
- Euphonium and tuba: low-register breath envelope and controlled harmonic density.

## Plucked, keyboard and percussion

- Harp: pluck transient and natural decay.
- Piano: hammer transient, velocity-dependent brightness and decaying partials.
- Celesta: short, bright inharmonic-like transient profile.
- Timpani: tuned percussion with pitch envelope and resonant decay.
- Later: orchestral percussion and mallet instruments.

## CPU strategy

- Share phase, pitch, interpolation and envelope primitives.
- Use small read-only profile tables and only partials below Nyquist.
- Model bow/reed/lip/hammer excitation with compact control-rate state and low-cost event-rate updates.
- Keep one shared reverb with section sends; never instantiate a reverb per player.
- Scale optional articulation detail before reducing event reliability or audio deadline margin.

## Current implementation status

The first C99 prototype has separate IDs and compact harmonic profiles for violin, viola, cello, contrabass, piccolo, flute, oboe, clarinet, bass clarinet, bassoon, contrabassoon, trumpet, French horn, trombone, bass trombone, euphonium, tuba, harp, piano, celesta and timpani. The FM1 integration maps MIDI Program Change values to those profiles for its two currently exposed parts.

These profiles are initial timbral sketches, not yet realistic acoustic instruments. Bowing, breath/lip/reed excitation, register-specific behavior, articulation libraries, player individuality and conductor coordination remain subsequent implementation stages.
