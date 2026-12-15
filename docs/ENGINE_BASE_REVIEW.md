# ORCH Base Engine — GitHub Source Review

**Decision:** build ORCH as a small, freestanding C/C++ orchestra engine inside the existing FM1 firmware shell. Reuse the proven FM1 audio/board integration from the user's Hawk Chua/Felucca codebase; use DaisySP selectively as a source of individual DSP primitives; write ORCH's event, orchestration, conductor, player-state and voice-allocation layers specifically for this project.

Do **not** adopt a desktop framework or import a complete unrelated synthesizer engine.

## 1. Shortlist and decision

| Candidate | What it does well | Why it is / is not the ORCH foundation |
|---|---|---|
| [Plieuw/hawk-chua](https://github.com/Plieuw/hawk-chua) | Real FM1 firmware, JieLi AC79 audio path, DMA/ISR integration, Q15 stereo render contract, host tests and firmware workflow. | **Platform foundation.** Keep its hardware/boot/audio boundary and adapt the render hand-off. Do not copy its complete synth voice architecture as the orchestra engine. |
| [DaisySP](https://github.com/daisyaudio/DaisySP) | Established embedded C++ DSP modules: oscillators, envelopes, filters, resonators, physical models and effects. MIT license is stated in its README and repository license file. | **DSP component source, not system architecture.** Cherry-pick or independently reimplement only small modules that pass FM1 fixed-point, memory and CPU tests. Avoid a wholesale dependency. |
| [Mejolov24/SynthCore](https://github.com/Mejolov24/SynthCore) | Small freestanding C++ synth helper, compile-time fixed-point types and no heap-oriented design. MIT. | Useful study/reference, but too small and too tightly coupled to a simple oscillator/ADSR/filter synth. Its current source has a duration-based ADSR helper rather than a complete gate/event lifecycle; it is not an orchestra/player architecture. |
| [Mutable Instruments / Clouds](https://github.com/pichenettes/eurorack) | High-quality embedded DSP examples and a useful reverb topology already reviewed in docs/REVERB_SOURCE_REVIEW.md. | **Algorithm reference only.** Its module/framework assumptions are not the FM1 application architecture. Port selected algorithms, not the module framework. |
| JUCE-based synth engines (e.g. [Spandan](https://github.com/cryparc/Spandan)) | Useful desktop real-time design ideas and test patterns. | Reject as firmware base: JUCE and desktop plugin/application assumptions are unnecessary overhead and do not match the FM1 target. |

## 2. Chosen architecture

The project should have four clean boundaries:

1. **FM1 platform adapter** — boot, HAL, MIDI/USB/BLE input, display/controls, DMA and codec output. Keep hardware register access here.
2. **ORCH musical engine** — timestamped events, part/section routing, conductor cues, player performance state, articulation scheduling and deterministic voice ownership.
3. **Instrument DSP** — shared instrument-family algorithms and compact per-player state. Avoid a separate complete synth/effects chain for every virtual musician.
4. **Shared output engine** — section buses, panning, shared effects, headroom management and Q15 stereo hand-off to the existing FM1 audio layer.

The musical engine must not depend on FM1 registers or UI headers. The platform adapter calls a narrow function such as orch_render_q15(out, frames) and passes timestamped events through bounded queues.

## 3. Runtime rules

- No heap allocation, mutex waits, file I/O, logging or unbounded loops in the audio callback.
- One canonical event timeline; deterministic ordering for simultaneous events.
- Note-on and note-off ownership tracked by event/voice IDs, not just pitch. Overlapping same-pitch notes must release correctly.
- Conductor output is limited to bounded performance controls: section timing cohesion, phrasing, dynamics and articulation cues. It cannot rewrite the source composition.
- Player models keep compact independent state (expression, articulation phase, vibrato/bow/breath proxy and transition state); shared tables and common modulation are reused where musically valid.
- Heavy work is split by rate: musical decisions at control/event rate, event scheduling at event rate, synthesis at audio rate.
- Reverb and other expensive effects are shared by section sends, not duplicated per player.
- Quality scaling sheds optional ornament density, micro-variation detail and expensive resonator layers before it ever compromises event ordering, note-off delivery or the audio deadline.

## 4. DSP strategy

Start with a small, predictable string-section voice:

- band-limited wavetable or harmonic oscillator as the stable excitation/source;
- compact envelope and expressive gain;
- a small number of instrument-specific resonant components;
- optional bow/noise transient layer;
- shared section bus and reverb.

Use DaisySP as a menu of reviewed algorithms, not as a mandatory runtime dependency. For each candidate module, record source file, license notice, numeric format, worst-case cycles, state bytes per instance and audible test results. Prefer fixed-point or integer-friendly implementations where the FM1 compiler and measurements require them.

Do not use a full physical model per player until profiling proves it fits. A hybrid model with shared coefficient tables and limited per-player state is the intended first implementation.

## 5. What we verified in the FM1 reference

The inspected Hawk Chua source describes the actual FM1 render boundary:

- ALNK0 / external codec audio path with a DMA half-buffer.
- Audio ISR renders fixed-size control blocks and writes interleaved stereo Q15 output into the free DMA half.
- The output is converted for the codec only after rendering.
- The code measures render time and has overload/lightening behavior.
- The README documents host tests and the JieLi toolchain build.

This makes Hawk Chua/Felucca a much stronger *platform base* than an unrelated embedded synth library. Preserve the existing boot, USB/update, board and audio plumbing unless a verified reason requires changing it.

The exact current sample rate, block sizes, memory map and available voice budget must still be taken from the selected firmware commit and measured build. Do not treat any one source comment or old configuration as a guaranteed hardware maximum.

## 6. Licensing and cherry-pick policy

- ORCH repository is GPL-3.0. Hawk Chua is GPL-3.0; reuse within the same project is license-compatible, while retaining copyright and notices.
- DaisySP is MIT according to its README and LICENSE; retain the MIT notice for any copied source files.
- SynthCore is MIT; retain its notice if any code is copied.
- Clouds source files carry their own MIT notices and may have dependencies; retain notices and inspect each dependency before copying.
- Do not copy code merely because a repository is public. Every imported file must have a recorded origin, license, local modifications and test coverage.

## 7. Implementation order

1. Freeze a known-good FM1 platform baseline and record the exact commit/toolchain/configuration.
2. Extract a narrow platform adapter around the existing audio callback and event input.
3. Implement and host-test the canonical event queue and note ownership.
4. Implement deterministic voice allocation and section buses.
5. Add one string voice and compact player-state model.
6. Add conductor cues and articulation scheduling without altering source notes.
7. Add shared reverb and optional instrument layers.
8. Build on FM1, then measure worst-case render time, RAM/pool usage and audible behavior with stress MIDI.

**Decision summary:** Hawk Chua/Felucca is the base for getting sound safely through the FM1. ORCH itself should be a new, lean musical engine. DaisySP supplies selectively reviewed DSP building blocks. SynthCore and desktop synths are references, not foundations.
