# FM1 integration boundary

Status: repository ownership correction and porting contract. This document records the audit of `Plieuw/orch:main` against `Plieuw/hawk-chua:orch/first-engine`. It does not claim that the current HAWK CHUA integration code has been merged into ORCH or that the FM1 target build is complete.

## 1. Source of truth

**`Plieuw/orch` is the canonical ORCH project.** Its `main` branch owns the portable orchestra engine, musical event model, Tonnetz, articulation/ornament processing, arp-pattern layer, instrument presets, tests, architecture, DSP budget and UI specification.

**`Plieuw/hawk-chua` is the FM1 platform/integration repository.** It owns the JieLi AC79 target, boot/runtime, audio DMA, LCD primitives, physical button/encoder scanning, storage/OTA and the guarded ORCH UI adapter. It may contain a thin integration copy or submodule/package of ORCH only when the import is explicitly versioned and reproducible. It must not become a second independently evolving ORCH engine.

Do not develop core musical behavior only in HAWK CHUA and later assume it exists in ORCH.

## 2. Audit findings (2026-12-15)

The canonical ORCH repository already contains:

- `firmware/include/orch_event.h` and `firmware/src/orch_event.c`: canonical event representation.
- `orch_tonnetz.h/.c`: four-lane P/L/R/HOLD Tonnetz path and step generation.
- `orch_arp.h/.c`: family-aware articulation/ornament transformer.
- `orch_arp_pattern.h/.c`: separate as-played/up/down/up-down/rotate pattern generator.
- `orch_engine.h/.c`: portable 16-voice engine prototype.
- `orch_instrument_preset.h/.c`: instrument preset metadata.
- Host tests for engine, Tonnetz, articulation/ARP and arp-pattern behavior.
- Architecture, CPU budget, reverb design, Tonnetz/ARP semantics and six-page UI design docs.

The HAWK CHUA branch contains FM1-specific `orch_ui.c`, `ui.c` routing and an `orch_sequence.c/.h` adapter. These files are **not automatically canonical**.

In particular, the HAWK CHUA sequence adapter was written against a different API revision: its assumed Tonnetz state/config fields and articulation enum/config surface do not match the current canonical headers in `Plieuw/orch`. The adapter must be reconciled and ported against the canonical headers; copying it verbatim would create a second incompatible implementation. Treat the HAWK branch's recent sequence-control commits as a prototype/reference only until the adapter has been rebuilt and tested in this repository.

The HAWK CHUA UI renderer uses target-specific LCD and encoder symbols. It belongs in the platform repository, not in the portable ORCH core. Its design and control contract belong here; its hardware drawing code does not.

## 3. Ownership map

| Concern | Canonical owner | FM1 integration responsibility |
|---|---|---|
| Event IDs, note lifecycle and event payload | ORCH event module | Translate MIDI/firmware input into canonical events |
| Tonnetz path and four source lanes | ORCH Tonnetz | Provide tempo/frame clock and route generated events |
| Arp pattern | ORCH arp-pattern module | Expose pattern controls and schedule bounded output |
| Articulation/ornaments | ORCH ARP module | Expose family-valid settings; preserve opt-in defaults |
| Instrument presets/ranges | ORCH preset module | Display names and apply selected preset through public API |
| Voice allocation and synthesis prototype | ORCH engine | Integrate audio callback/DMA and profile target CPU/RAM |
| Shared reverb | ORCH design + selected portable implementation | Bind to target audio graph and validate memory/CPU |
| Six-page information architecture | ORCH UI specification | Render with native FM1 LCD primitives |
| Buttons, encoders, LEDs, display, storage, OTA | HAWK CHUA | Keep ORCH build guarded; preserve legacy behavior when disabled |
| Scene schema and musical defaults | ORCH | Use HAWK storage only as persistence backend |

## 4. Porting rules

1. Port or adapt **one canonical module at a time** from this repository into the FM1 integration.
2. Keep public headers in `firmware/include`; do not maintain a second handwritten copy of the same API in HAWK CHUA.
3. The FM1 adapter may convert platform timestamps and input values, but it must not fork musical algorithms or reinterpret event ownership.
4. UI calls public control/getter functions from the main/control loop only. No UI code writes engine structs directly or executes in the audio callback.
5. The Tonnetz sequence controller must use the canonical `orch_tonnetz_config_t`, `orch_tonnetz_state_t`, `orch_event_t` and current ARP/arp-pattern APIs. Add a portable controller module here first, with host tests, before integrating it into HAWK CHUA.
6. Keep chord arpeggiation and ornament/articulation transformation separate. The pattern layer must not alter Tonnetz harmony. Ornament probability/density remains zero unless explicitly enabled by the user or preset.
7. Do not expose a 128-parameter surface. Instrument choice is preset-first; only musically meaningful controls appear on the six pages.
8. Keep the shared stereo reverb as one orchestra-level resource with section sends. Do not instantiate one reverb per player.
9. Hardware-specific code must remain behind the ORCH compile guard. With ORCH disabled, the legacy HAWK CHUA UI and preset meanings must remain unchanged.
10. A successful host test is not a target-build or hardware test. Report each separately.

## 5. Safe next implementation sequence

1. Add a portable sequence/control adapter to this repository that composes the existing Tonnetz, arp-pattern and articulation modules without duplicating them.
2. Add host tests for live edits: changing a path step, lane mask, velocity, gate, pattern mode/rate and articulation probability must not corrupt active note IDs or reset unrelated state.
3. Add a small public ORCH control/readback API for the six-page UI. Avoid direct struct access from the platform layer.
4. Integrate the versioned ORCH core into HAWK CHUA and record the exact ORCH commit used.
5. Port the six-page renderer/control binding in HAWK CHUA, then verify both ORCH-enabled and legacy builds.
6. Only after target build succeeds, measure FM1 CPU, RAM, audio deadline, DMA behavior and actual voice capacity. Hardware listening tests remain a release gate.

## 6. Related implementation

- [ORCH UI implementation plan](ORCH_UI_IMPLEMENTATION_PLAN.md)
- [ORCH UI visual specification](ORCH_UI_VISUAL_SPEC.md)
- [Architecture](ARCHITECTURE.md)
- [Tonnetz, sequence and ARP semantics](TONNETZ_SEQUENCE_ARP.md)
- [DSP budget](DSP_BUDGET.md)
- [Shared reverb design](REVERB_DESIGN.md)

FM1 platform prototype reference: [HAWK CHUA ORCH UI contract](https://github.com/Plieuw/hawk-chua/blob/orch/first-engine/docs/ORCH_UI_SIMPLE.md).
