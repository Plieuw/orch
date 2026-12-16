# ORCH — FM1 Virtual Orchestra

A CPU-conscious, human-directed virtual orchestra for the M-VAVE FM1.

The user is the composer and conductor. ORCH provides intelligent virtual players that interpret written/generated parts with coordinated ensemble timing, phrasing, dynamics and instrument-specific articulation. It does **not** autonomously rewrite the composition.

## Design principles

1. **Human-directed:** notes, harmony, form and musical intent remain under the user's control.
2. **Intelligent performance:** player models and a conductor layer make parts feel performed rather than mechanically triggered.
3. **Musical separation:** composition, orchestration, performance logic and audio synthesis are independent subsystems.
4. **CPU-aware:** event/control-rate intelligence; bounded audio-rate DSP; shared resources where musically valid.
5. **Graceful degradation:** reduce optional detail before compromising timing, note-off correctness or core musical behavior.
6. **Hardware truth:** performance targets must be measured on the actual FM1; no assumed voice count or CPU budget is treated as guaranteed.

## ORCH identity

ORCH is a native orchestral instrument, not Hawk Chua with orchestral presets. Hawk Chua/Felucca supplies the proven FM1 platform boundary; ORCH owns its musical engine, player/section model, instrument-family sound generation, conductor, articulation and shared orchestral mix.

Read **[ORCH Identity and Engine Boundary](docs/ORCH_IDENTITY.md)** before proposing synthesis or firmware reuse.

## System overview

```text
Human input / MIDI
       |
Composition tools (Tonnetz, user sequence, harmony)
       |
Orchestration & part assignment
       |
Conductor (tempo map, phrase cues, dynamics, cohesion)
       |
Player performance models
       |
Articulation / ornament event scheduler
       |
ORCH voice allocator and instrument-family DSP
       |
Section buses / shared orchestral reverb
       |
FM1 platform audio output
```

## Initial milestones

- [ ] M0 — Hardware and firmware baseline: identify chipset, audio callback, sample rate, block size, memory and current voice limits.
- [ ] M1 — Architecture and deterministic event model.
- [ ] M2 — Conductor and ensemble-cohesion control layer.
- [ ] M3 — Player state and instrument-family performance profiles.
- [ ] M4 — Articulation and ornament scheduler.
- [ ] M5 — Tonnetz and sequencer integration.
- [ ] M6 — First playable string-section prototype.
- [ ] M7 — CPU profiling, stress tests and graceful quality scaling.

## Documentation

- [ORCH FM1 installation guide](https://plieuw.github.io/orch/)
- [ORCH identity and Hawk Chua boundary](docs/ORCH_IDENTITY.md)
- [FM1 platform boundary: remove CHUA instrument code, preserve MIDI and BLE-MIDI](docs/ORCH_PLATFORM_BOUNDARY.md)
- [Architecture and implementation plan, including the unified conductor](docs/ARCHITECTURE.md)
- [Tonnetz, sequencer and ARP interpretation](docs/TONNETZ_SEQUENCE_ARP.md)
- [32-instrument catalogue and profile metadata](docs/INSTRUMENT_CATALOGUE.md)
- [ORCH six-page UI implementation plan and agent handoff](docs/ORCH_UI_IMPLEMENTATION_PLAN.md)
- [ORCH visual UI specification and six screen previews](docs/ORCH_UI_VISUAL_SPEC.md)
- [Base engine source review and architecture decision](docs/ENGINE_BASE_REVIEW.md)
- [Shared orchestral reverb design](docs/REVERB_DESIGN.md)
- [External reverb source review and cherry-pick plan](docs/REVERB_SOURCE_REVIEW.md)
- [DSP and memory budget](docs/DSP_BUDGET.md)

## Status

Host-side orchestral engine prototype: instrument catalogue, shared dual-table excitation, Tonnetz, ARP pattern/ornament generation, articulation-aware events and the unified conductor scheduler are implemented and covered by host CI. This is not yet a complete FM1 firmware integration. No target build, measured polyphony, CPU/RAM profile or hardware listening result is claimed.

## Host conductor integration

The current integration entry point is `orch_conductor_t`. The FM1 player/audio
callback should own one instance, configure the part presets and Tonnetz phrase,
then call `orch_conductor_render()` for each output block. Enable the autonomous
sequence clock with `orch_conductor_set_sequence()`; ARP and ornaments remain
optional bounded event-rate stages. See [the conductor architecture](docs/ARCHITECTURE.md)
for the API path and the remaining target-firmware integration boundary.
