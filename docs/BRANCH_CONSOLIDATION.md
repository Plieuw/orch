# ORCH branch consolidation and firmware integration

**Canonical repository:** `Plieuw/orch`  
**Engine integration base:** `fm1-integration`  
**Current UI consolidation branch:** `integration/orch-canonical-ui`  
**Related ORCH PR:** [#2](https://github.com/Plieuw/orch/pull/2)  
**FM1 platform repository:** [`Plieuw/hawk-chua`](https://github.com/Plieuw/hawk-chua)

## Purpose

This document records the branch audit before consolidating the orchestra engine and its FM1 interface. The goal is one coherent, testable ORCH implementation with the native FM1 UI, while preserving the existing HAWK CHUA firmware when ORCH mode is disabled.

A branch is not integrated merely because it contains files with matching names. Event structures, note ownership, queue semantics, and public APIs must agree before code is copied or merged.

## Audited branches

| Repository / branch | Role | Decision |
|---|---|---|
| `Plieuw/orch:main` | Original project baseline | Preserve; do not overwrite directly |
| `Plieuw/orch:feature/orch-engine-prototype` | Earlier engine, event-heap and sequence prototype | Selectively reuse ideas/tests only; do not merge wholesale |
| `Plieuw/orch:fm1-integration` | Current canonical portable engine, scheduler, conductor, presets, Tonnetz, ARP pattern and UI contract | Current integration source of truth |
| `Plieuw/hawk-chua:orch/first-engine` | FM1-specific renderer, input routing and platform integration prototype | Port/adapt platform pieces after API reconciliation; do not copy old core modules verbatim |
| `Plieuw/hawk-chua:main` | Existing HAWK CHUA firmware | Preserve legacy behavior |

## Why the older ORCH branch is not merged wholesale

The earlier `feature/orch-engine-prototype` branch contains an older event queue and sequence layer (`orch_event.c`, `orch_sequence.c`) built around a different event schema and queue API. The current `fm1-integration` branch instead has:

- a bounded atomic-batch scheduler in `orch_scheduler.c`;
- conductor and performance adapters;
- current Tonnetz lane-role/range support;
- a separate chord ARP-pattern generator;
- preset metadata and host tests.

The old event queue uses event kinds and fields that are not present in the current canonical event header. The old sequence module calls legacy queue functions and older Tonnetz configuration members. Combining those files by path or cherry-picking the entire branch would create duplicate event ownership and incompatible APIs. Its useful behavior must be reimplemented against the current contracts, not pasted in.

## HAWK CHUA renderer audit

The `orch/first-engine` branch contains the initial native 240×124 LCD renderer. A test integration branch, `Plieuw/hawk-chua:orch/beta-0.2.0`, now extends it with six-page primary controls and a single shared stereo room.

However, the renderer currently includes the HAWK-side `orch_sequence.h` API. That sequence API is not the same as the current portable ORCH Tonnetz/ARP-pattern/scheduler API. The beta now wires part pan/range, CC11/CC2, ornament controls and primary shared-room controls. The renderer still targets the HAWK branch's older engine/sequence API, not the canonical portable engine in this repository. Section-send editing, versioned scene persistence, complete event/API reconciliation and external MIDI readback validation remain incomplete. It is a platform test candidate, not a safe drop-in UI for the canonical engine.

The native drawing code belongs in HAWK CHUA because it depends on its LCD primitives, button scanner and firmware globals. The page model, control contract, scene schema and tests belong here in ORCH. The current seven-page requirement (SEQ and ARP on separate pages) is recorded in [ORCH_UI_CANONICAL_PORT.md](ORCH_UI_CANONICAL_PORT.md).

## Consolidation contract

1. **One event lifecycle:** live MIDI, Tonnetz and ARP-pattern events enter the same canonical scheduler and use one note-ID ownership model.
2. **No silent musical edits:** conductor and performance layers may shape expression, excitation and articulation metadata, but must preserve principal pitch, note identity and source timing unless a specific bounded articulation creates traceable child events.
3. **Preset-first interaction:** instrument selection loads family, playable range, role, envelope and articulation defaults. The UI does not expose a 128-parameter surface.
4. **Four Tonnetz lanes are musical lanes, not four fixed DSP voices.** Part assignment and divisi allocation remain separate.
5. **One shared stereo room:** reserve 64 KiB in the large pool; do not instantiate one reverb per part.
6. **Six ORCH pages:** HOME, PART, ENVELOPE, PERFORMANCE, TONNETZ and SPACE. GLO/MIDI remains the existing platform page.
7. **Legacy isolation:** all ORCH renderer and routing code must be guarded by the ORCH build option; the non-ORCH build must retain existing behavior.
8. **Bounded real-time work:** no heap allocation, UI drawing, unbounded search or articulation planning in the audio callback.

## Integration sequence

### Phase A — portable core (this repository)
- [x] Establish canonical engine and platform boundary.
- [x] Fixed-capacity voice engine prototype and host tests.
- [x] Bounded scheduler with atomic batch enqueue and paired note-off generation.
- [x] Conductor phrase/dynamics cues and section expression adapter.
- [x] Tonnetz P/L/R/HOLD, four role-aware lanes and bounded voice-leading.
- [x] ARP-pattern generator kept separate from ornament/articulation transformer.
- [x] Instrument preset metadata for family, range, role, envelope and default articulation.
- [ ] Reconcile preset articulation gate with the scheduler's explicit duration ownership (do not shorten an event twice).
- [ ] Add public readback/setter APIs for all six UI pages; UI must not access engine internals.
- [ ] Add versioned ORCH scene save/load and compatibility tests.
- [x] Add one shared stereo reverb implementation and host-side memory/control tests; target memory/CPU measurement remains open.

### Phase B — FM1 platform adapter (HAWK CHUA)
- [ ] Freeze and consume the canonical ORCH public headers.
- [ ] Port the six-page renderer to the current canonical APIs.
- [x] Wire primary HOME/PART/ENVELOPE/PERFORMANCE/TONNETZ/SPACE controls through the existing FM1 page buttons and four encoders in `orch/beta-0.2.0` (SELECT-switched section-send focus is also wired).
- [ ] Implement preset selection and scene save/load without changing legacy presets.
- [x] Add stage position, part range, expression/pressure, Tonnetz path, ornament controls and primary shared-room controls in the beta; [ ] finish full ARP-pattern focus and versioned scene persistence.
- [ ] Verify actual button scan codes, LED behavior, LCD bounds and encoder scaling.
- [ ] Compile both `FELUCCA_ORCH=1` and `FELUCCA_ORCH=0` target configurations.

### Phase C — release validation
- [ ] Full JieLi AC79 target build and linker-map review.
- [ ] Measure audio-block CPU, RAM, DMA timing and worst-case voice load.
- [ ] Verify note-off integrity, scheduler overflow and voice stealing under stress.
- [ ] Measure the shared reverb against the protected 64 KiB reserve.
- [ ] Review all six screens on the physical FM1 display and regression-test legacy mode.
- [ ] Hardware listening test before describing the firmware as installable/release-ready.

## Current validation status

The canonical ORCH host workflow passed after the preset initializer correction:

- [ORCH host tests — run 49662520512](https://github.com/Plieuw/orch/actions/runs/49662520512)
- [ORCH PR #2](https://github.com/Plieuw/orch/pull/2)

This validates the portable host test suite only. It does **not** establish a complete AC79 firmware build, LCD integration, FM1 real-time performance, or physical hardware operation.

## Release definition

ORCH is ready to call a working FM1 firmware only when the canonical portable engine and the HAWK CHUA platform adapter build together, all six pages are wired, the legacy build remains unchanged, and the target validation checklist above has passed. A host-tested engine prototype or SVG screen preview alone is not a flashable firmware release.
