# ORCH Identity — A Native Orchestral Instrument

## Why this document exists

ORCH must not become Hawk Chua with orchestral presets. Hawk Chua is a proven FM1 firmware and hardware integration reference; it is not the musical identity or synthesis architecture of ORCH.

This document makes the distinction explicit and governs future implementation and review.

## Product identity

ORCH is a compact, expressive virtual orchestra: a set of coordinated instrument sections that perform the musician's notes as an ensemble.

The musician supplies the musical material and remains in control. ORCH interprets that material through instrument-specific response, section behavior, articulation, phrasing, dynamics and shared acoustic space. Its intelligence is musical and bounded, not generative composition.

The intended result is not a general-purpose subtractive synthesizer with orchestral labels. It is an ensemble instrument whose primary concepts are:

- **Sections and players**, not generic synth voices.
- **Parts and divisi**, not merely one global polyphony pool.
- **Performance and articulation**, not only oscillator/envelope presets.
- **Expression and phrasing**, not a static velocity-to-volume mapping.
- **One shared acoustic space**, not an effect chain duplicated per voice.
- **A conductor relationship**, not autonomous composition.

## The boundary with Hawk Chua

### Reuse from the FM1 firmware platform

Keep or adapt only the platform services that are necessary and proven:

- boot, board initialization and codec setup;
- JieLi AC79 audio/DMA integration and stereo Q15 output boundary;
- USB, BLE and MIDI transport plumbing;
- display, buttons, knobs and update/install workflow;
- watchdog, timing and hardware-safe diagnostics;
- carefully selected low-level utilities after source and license review.

These are platform facilities. Their presence does not define ORCH's sound engine.

### ORCH-owned systems

Implement and maintain these as ORCH-native modules with their own interfaces and tests:

- canonical musical event timeline and note ownership;
- composition input adapters and Tonnetz/sequence integration;
- part, section, instrument and divisi model;
- conductor and ensemble-cohesion controller;
- compact player-performance state;
- articulation and transition scheduler;
- ORCH voice allocator and section-aware overload policy;
- instrument-family excitation and tone-generation algorithms;
- section mixing, panning and shared orchestral reverb;
- orchestral expression mapping and preset semantics.

Do not import Hawk Chua's complete oscillator, filter, envelope, voice, modulation or preset architecture as the default ORCH engine. An individual DSP primitive may be reused only after a documented comparison shows that it serves the ORCH instrument model better than a small native implementation.

## Sound-engine character

ORCH should be built around instrument behavior rather than a menu of unrelated synthesis engines.

### Instrument voice model

A player voice is a compact performance-aware renderer. It receives a note lifecycle and performance controls, then combines a small set of reusable sound-generation primitives:

1. **Excitation/source** — a band-limited harmonic source, wavetable, or other instrument-appropriate excitation.
2. **Body/tone formation** — economical spectral weighting and selected resonant modes that establish the instrument family's identity.
3. **Articulation layer** — attack transient, bow/breath/noise proxy, short-note behavior or transition behavior where appropriate.
4. **Performance layer** — expression, vibrato, dynamic response and phrase-dependent behavior.
5. **Section output** — level, pan and send to the shared room.

The model is deliberately hybrid. It should not attempt a costly full physical simulation for every player, nor collapse all instruments into the same generic oscillator/filter voice.

### Instrument families

Use data-driven profiles, but profiles must select meaningful family behavior rather than just change a waveform and ADSR.

- **Strings:** sustained bow-energy behavior, evolving harmonic balance, controlled vibrato, legato transitions and short/bowed or pizzicato modes as supported.
- **Woodwinds:** breath-energy proxy, attack/noise balance, register-dependent tone and phrase-shaped breath response.
- **Brass:** pressure/energy proxy, firm or soft attacks, register-dependent brightness and controlled dynamic response.
- **Percussion:** transient/body/decay models with bounded rolls or repeated strokes where supported.

Do not claim a family is implemented until its voice model and listening tests demonstrate a distinct, useful result.

## Musical intelligence

The conductor coordinates; it does not compose.

- Preserve source pitches, note ownership and intended durations.
- Keep all timing offsets bounded, deterministic and reversible.
- Use correlated section-level phrasing with small stable player differences, not independent random wobble.
- Treat CC11 Expression as a primary continuous performance control. Treat CC2 Breath as an additional timbral/energy control where the selected instrument profile supports it. Neither should be reduced to an arbitrary global volume knob.
- Keep velocity primarily responsible for note initiation and initial energy, with profile-specific response.
- Add articulation and ornaments only when explicitly enabled or requested by the part/preset.
- Ensure bypass returns to the plain source performance.

## Sequencing and Tonnetz

The sequencer and Tonnetz are composition tools, not hidden behavior inside the synth voice.

- External MIDI, user-authored sequence and Tonnetz-generated material enter the same canonical event model.
- Tonnetz may generate or propose notes when the musician uses it; downstream orchestration must not silently reharmonize them.
- Sequencer timing, note ownership and note-off behavior must remain deterministic.
- Divisi distributes a part across eligible players/voices without losing source-event traceability.
- Arpeggiation and sequencing must use the same event lifecycle and performance pipeline as live MIDI.

## CPU and memory philosophy

The orchestra must scale by sharing what is musically common while preserving independent state where performance requires it.

Share read-only tables, common clocks, section modulation, coefficient data and effects. Keep note phase, envelope, expression, articulation and lifecycle state independent per active player.

Run conductor and phrase interpretation at bounded control/event rates. Keep the audio callback limited to deterministic rendering and mixing. No heap allocation, blocking locks, file I/O or unbounded work in the callback.

Graceful degradation must remove optional ornament density, micro-variation and secondary resonances before it compromises pitch, event ordering, note-off delivery, dry output or the DMA deadline.

The shared reverb is a reserved orchestra subsystem. Its memory and CPU cost must be measured alongside voice load, not added after the voice-count target has consumed the budget.

## Architecture review rules

Every proposed reuse from Hawk Chua or another project must answer:

1. Is this a platform service or a musical-engine decision?
2. Does it preserve ORCH's section/player/event model?
3. Does it have a compatible license and retained notices?
4. What is its fixed memory cost and worst-case processing cost on the FM1?
5. Does it improve the sound in a repeatable A/B test?
6. Can it be bypassed or replaced without coupling ORCH's musical logic to the donor code?

If a module imports Hawk Chua's generic synth assumptions into ORCH, reject or isolate it unless a documented test proves that this is the best fit.

## Implementation order

1. Freeze the FM1 platform adapter and document its exact source revision.
2. Build the ORCH-native event model, note ownership and deterministic scheduler.
3. Build section/part/player data structures and divisi allocation.
4. Implement one distinctive string-family voice and its expression response.
5. Add conductor coordination and articulation without changing source notes.
6. Add woodwind, brass and percussion family models incrementally.
7. Integrate Tonnetz and sequencer as event sources.
8. Add shared stereo orchestral reverb and section sends.
9. Profile combined arrangements and tune quality tiers against measured hardware limits.

## Acceptance test

ORCH is not considered distinct merely because its UI, presets or documentation use orchestral names.

It must demonstrate, in an A/B build on the same FM1 platform:

- a separate ORCH event/section/player architecture;
- instrument-family behavior that is not just Hawk Chua oscillator/filter presets;
- expressive CC11 and profile-aware CC2 behavior;
- reliable overlapping note ownership and note-off;
- section-aware divisi and mixing;
- a shared stereo room;
- measured CPU, memory and deadline behavior.

Until these tests pass, describe the work as architecture or prototype—not as a completed orchestra engine.
