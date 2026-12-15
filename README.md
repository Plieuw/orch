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
Voice allocator and instrument DSP
       |
Shared mix / effects / audio output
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

## Prototype

- [Portable voice/render prototype](firmware/src/orch_engine.c) — experimental audio engine, not yet the completed orchestra architecture.
- [Canonical event contract](firmware/include/orch_event.h) and [queue implementation](firmware/src/orch_event.c) — used by the standalone renderer; FM1 platform integration remains pending.
- [Host regression tests](tests/test_orch_engine.c) and [event queue tests](tests/test_orch_event.c)
- [Event model design](docs/EVENT_MODEL.md) and [milestone test plan](docs/TEST_PLAN.md)

## Documentation

- [Architecture and implementation plan](docs/ARCHITECTURE.md)
- [Base engine source review and architecture decision](docs/ENGINE_BASE_REVIEW.md)
- [Shared orchestral reverb design](docs/REVERB_DESIGN.md)
- [External reverb source review and cherry-pick plan](docs/REVERB_SOURCE_REVIEW.md)
- [DSP and memory budget](docs/DSP_BUDGET.md)

## Status

Early architecture stage. No claim of working firmware, measured polyphony or validated FM1 performance is made yet.
