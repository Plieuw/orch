# ORCH — FM1 Virtual Orchestra

A CPU-conscious, human-directed virtual orchestra for the M-VAVE FM1.

The user is the composer and conductor. ORCH provides intelligent virtual players that interpret written/generated parts with coordinated ensemble timing, phrasing, dynamics and instrument-specific articulation. It does **not** autonomously rewrite the composition.

- [Branch consolidation and FM1 firmware integration](docs/BRANCH_CONSOLIDATION.md)
- [Whole-code orchestral implementation audit](docs/ORCHESTRAL_CODE_AUDIT.md)
- [CPU-efficient full-orchestra instrument implementation plan](docs/INSTRUMENT_IMPLEMENTATION_CPU_PLAN.md)

## Design principles

1. **Human-directed:** notes, harmony, form and musical intent remain under the user's control.
2. **Intelligent performance:** player models and a conductor layer make parts feel performed rather than mechanically triggered.
3. **Musical separation:** composition, orchestration, performance logic and audio synthesis are independent subsystems.
4. **CPU-aware:** event/control-rate intelligence; bounded audio-rate DSP; shared resources where musically valid.
5. **Graceful degradation:** reduce optional detail before compromising timing, note-off correctness or core musical behavior.
6. **Hardware truth:** performance targets must be measured on the actual FM1; no assumed voice count or CPU budget is treated as guaranteed.

## ORCH identity

ORCH is a native orchestral instrument, not Hawk Chua with orchestral presets. Hawk Chua/Felucca supplies the proven FM1 platform boundary; ORCH owns its musical engine, player/section model, instrument-family sound generation, conductor, articulation and shared orchestral mix.

Read **[ORCH Identity and Engine Boundary](docs/ORCH_IDENTITY.md)** and **[FM1 Integration Boundary](docs/FM1_INTEGRATION_BOUNDARY.md)** before proposing synthesis or firmware reuse.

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
- [FM1 integration boundary and porting contract](docs/FM1_INTEGRATION_BOUNDARY.md)
- [Architecture and implementation plan](docs/ARCHITECTURE.md)
- [CPU-efficient full-orchestra instrument implementation plan](docs/INSTRUMENT_IMPLEMENTATION_CPU_PLAN.md)
- [Conductor engine and control contract](docs/CONDUCTOR_ENGINE.md)
- [Tonnetz, sequencer, ARP and preset-driven orchestral registers](docs/TONNETZ_SEQUENCE_ARP.md)
- [ORCH six-page UI implementation plan and agent handoff](docs/ORCH_UI_IMPLEMENTATION_PLAN.md)
- [ORCH visual UI specification and six screen previews](docs/ORCH_UI_VISUAL_SPEC.md)
- [Base engine source review and architecture decision](docs/ENGINE_BASE_REVIEW.md)
- [Shared orchestral reverb design](docs/REVERB_DESIGN.md)
- [External reverb source review and cherry-pick plan](docs/REVERB_SOURCE_REVIEW.md)
- [DSP and memory budget](docs/DSP_BUDGET.md)
- [Event scheduler and note lifecycle](docs/EVENT_SCHEDULER.md)
- [Shared orchestral reverb implementation](docs/ORCH_REVERB.md)

## Status

Early architecture and portable engine prototype stage. The new instrument document is an implementation specification, not completed DSP. No claim of working FM1 firmware, measured polyphony or validated FM1 performance is made yet.

A separate FM1 test candidate is being assembled in [`Plieuw/hawk-chua:orch/beta-0.2.0`](https://github.com/Plieuw/hawk-chua/tree/orch/beta-0.2.0), tracked by [draft PR #9](https://github.com/Plieuw/hawk-chua/pull/9). Its strict host tests and sanitizers pass; the JieLi target build and hardware profiling are still pending. This branch is not yet a validated flashable release.
