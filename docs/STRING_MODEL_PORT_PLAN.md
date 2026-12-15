# ORCH string-player model: port and validation plan

**Status:** source review and port contract; not yet integrated DSP.  
**Reference implementation:** [Himalia Strings v1.58.0-beta](https://github.com/Plieuw/himalias/blob/himalia-strings-v1.58.0-beta/IOCore/HimaliaSketch/strings_engine.h).

## Why this is the right direction

The current ORCH renderer is still a generic waveform generator. A playable orchestra needs an instrument to behave like an instrument under a player's gesture.

The Himalia string engine provides a much closer reference than a subtractive oscillator:
- A bowed-string digital waveguide with separate neck-side and bridge-side delay segments.
- A bow/string friction junction intended to reproduce stick-slip motion.
- Loss at the bridge and a rigid nut boundary.
- Instrument-body modal resonances.
- Separate excitation modes for bow, pluck and strike.
- Articulation-dependent bow position, pressure, speed, attack and ring-out.
- Per-player intonation, vibrato, timing, dynamics, pan and humanization.
- Phrase interpretation that reacts to note spacing, rests, leaps, note length and accents.

These are player and instrument behaviors, not generic synth controls.

## What must not be copied wholesale

The reference is a C++ floating-point engine designed and benchmarked for ATSAMD51, not the FM1 target:
- It uses C++ structs/references and math.h functions; ORCH's portable engine is C99.
- It runs at 47,619 Hz in the reference configuration.
- It defines six string players.
- Each player contains a 2,048-sample neck delay and a 512-sample bridge delay, both float: 10,240 bytes of delay storage per player, about 60 KiB for six players before body modes, history and other state.
- It uses per-sample floating-point nonlinear and resonant processing, plus control-rate transcendental functions.
- Its reported CPU measurements are for Cortex-M4F and cannot be treated as FM1/AC79 measurements.

Do not paste this header into ORCH, do not raise ORCH voice count based on the six-player reference, and do not assume the target has a hardware FPU or the same audio rate.

## ORCH port architecture

Keep the musical decision layer separate from the sample loop:

1. **Control-rate player planning**
   - Resolve instrument, register, articulation and phrase context.
   - Calculate target string length, bow contact position, bow speed/pressure, dynamic intent, vibrato target and player timing.
   - Use bounded lookup tables or precomputed coefficients for values needed by the audio loop.
2. **Per-player physical state**
   - Two waveguide delay segments, bridge-loss state, bow-friction state, excitation state, body-mode state and release state.
   - State belongs to a virtual player, not to an arbitrary generic synth voice.
3. **Audio-rate rendering**
   - One bounded waveguide/friction update per active player.
   - No heap, locks, file access or unbounded loops.
   - Avoid powf, logf, expf, atan2f and table construction in the sample callback.
4. **Section bus**
   - Sum players by the canonical ORCH section assignment.
   - Apply seating and section balance.
   - Send the section buses to the one shared orchestral reverb, the only FX layer.

## Memory and CPU gates

Before committing to the production delay representation:
- Measure target RAM and audio-block deadline from the actual FM1 platform integration.
- Compare 16-bit fixed point, 32-bit fixed point and float only if the target has a proven efficient FPU.
- Test delay-line lengths against the lowest playable note of each string instrument.
- Profile one player, four players, eight players and full ensemble separately.
- Reserve memory for the shared reverb and platform DMA buffers before assigning the remainder to instrument state.
- If quality must degrade, reduce optional player detail or oversampling before changing note timing, pitch accuracy or note-off ownership.

## First implementation slice

Build a standalone C99 string-player module without changing the existing engine renderer yet:
- One player state and init/reset API.
- Fixed-size delay storage with explicit maximum delay.
- Pitch-to-delay conversion performed outside the sample loop.
- Bow excitation and a stable, bounded feedback loop.
- Release behavior that lets the string/body ring naturally.
- Tests for pitch accuracy, finite output, sustain stability, release, maximum amplitude, memory size and deterministic reset.

Only after the standalone model passes host tests should it be connected to the player-aware scheduler and engine. Keep the current generic renderer clearly labelled as a temporary test renderer until the physical string model is integrated.

## Later family models

The string model is not a template to disguise other families. Each family needs its own physical excitation and resonator:
- Woodwinds: air-column/reed excitation and register-dependent resonances.
- Brass: lip/air-pressure excitation and bore resonances.
- Percussion: instrument-specific impact excitation and modal decay.

All families share orchestral player ownership, conductor cues, section buses and the central room, not a common oscillator/filter voice.

## Acceptance criteria

A string model is not accepted because it merely produces sound. It must:
- Hold stable pitch across its playable register.
- Respond continuously and musically to dynamics.
- Produce distinct legato, détaché, staccato, spiccato and pizzicato behavior.
- Support controlled vibrato and portamento without pitch discontinuities.
- Give section players small independent timing/intonation differences without chorus-like detuning.
- Release naturally and remain stable under dense chords.
- Meet measured FM1 CPU/RAM/DMA limits with headroom.
