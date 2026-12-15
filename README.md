# ORCH — FM1 Virtual Orchestra

A CPU-conscious, human-directed virtual orchestra for the M-VAVE FM1.

The musician remains the composer and musical director. ORCH provides coordinated virtual players with instrument-family behavior, phrasing, dynamics, articulation and ensemble cohesion. Its conductor is performance intelligence only: it never composes, deletes, transposes, reharmonizes or silently rewrites source notes or the user's Tonnetz path.

## Current project status

**Portable prototype + host-tested musical/event core. Not yet a hardware-validated standalone FM1 firmware release.**

The portable C prototype currently has:
- Fixed-storage renderer with **8 voice slots** (prototype capacity, not measured FM1 polyphony).
- 38 first-pass instrument profiles. These are timbral sketches, not samples or complete physical models.
- 128-entry fixed timestamp min-heap with absolute target-frame scheduling and note-ownership metadata.
- Deterministic P/L/R/HOLD Tonnetz transforms and four bounded register lanes.
- Opt-in ARP articulation/ornament planning, with zero ornament probability/density by default.
- Per-part CC2 excitation and CC11 expression controls with section gain; neutral defaults preserve the previous balance.\n- Host tests for engine, event queue, Tonnetz, ARP, sequence integration, performance controls and sanitizers.

The separate [HAWK CHUA integration branch](https://github.com/Plieuw/hawk-chua/tree/orch/first-engine) carries the current FM1 platform/firmware integration. It is not the ORCH product repository and its build artifacts must not be confused with a standalone ORCH release.

See the [authoritative project status and implementation contract](docs/PROJECT_STATUS.md) before interpreting feature or validation claims.

## Architecture

```text
User / MIDI / external sequence
             |
       Source note layer
             |
   Tonnetz (optional composition source)
             |
     Orchestration / divisi
             |
    Conductor + player models
             |
      ARP articulation layer
             |
  Canonical event scheduler / ownership
             |
       Shared voice allocator
             |
  Instrument-family synthesis / sections
             |
   Dry master + shared stereo reverb
             |
          FM1 output
```

Tonnetz is the user-directed harmonic-path sequencer. ARP in ORCH mode is a downstream articulation/ornament layer, not a second independent arpeggiator. Existing ARP/KARMA/SEQ behavior remains the firmware compatibility contract outside ORCH mode.

## Documentation

- [Project status and implementation contract](docs/PROJECT_STATUS.md)
- [Architecture and implementation plan](docs/ARCHITECTURE.md)
- [Canonical event model](docs/EVENT_MODEL.md)
- [Tonnetz + ARP concept](docs/TONNETZ_ARP_CONCEPT.md)
- [Tonnetz / ARP implementation notes](docs/ARP_SEQ_PERFORMANCE.md)
- [Instrument families](docs/INSTRUMENT_FAMILIES.md)
- [DSP and memory budget](docs/DSP_BUDGET.md)
- [Shared stereo reverb design](docs/REVERB_DESIGN.md)
- [Reverb source review and cherry-pick decisions](docs/REVERB_SOURCE_REVIEW.md)
- [Base engine source review](docs/ENGINE_BASE_REVIEW.md)
- [Validation plan](docs/TEST_PLAN.md)

## Build and tests

The portable host test workflow is [ORCH host tests](.github/workflows/orch-host.yml). A passing host workflow validates portable C behavior only; it does not prove FM1 audio, CPU/RAM limits, maximum polyphony or hardware stability.

## Installation and site

- [ORCH project / installation status page](https://plieuw.github.io/orch/)
- [Page source](index.html)
- [FM1 integration branch](https://github.com/Plieuw/hawk-chua/tree/orch/first-engine)
- [Integration PR](https://github.com/Plieuw/hawk-chua/pull/8)

There is not yet a standalone ORCH firmware artifact to flash from this repository. Follow the project status page for the current integration boundary and build state.
