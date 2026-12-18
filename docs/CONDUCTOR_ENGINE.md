# ORCH Conductor — portable control model

Status: first deterministic host-side conductor module. This is a bounded control/event-rate component, not a claim of acoustic realism or completed FM1 integration.

## Role

The conductor coordinates the orchestra's interpretation of user-authored material. It does not compose, reharmonize, transpose, add or delete principal notes. The Tonnetz and live MIDI remain the musical sources; the conductor supplies shared musical context.

The conductor is a first-class engine subsystem and a visible concept on ORCH HOME / PERFORMANCE.

## First implementation

The portable module is in:

- `firmware/include/orch_conductor.h`
- `firmware/src/orch_conductor.c`
- `tests/test_orch_conductor.c`

It receives the current musical tick from the upstream clock/scheduler and emits a compact cue:

- beat index and beat phase;
- bar index and downbeat pulse;
- phrase phase;
- deterministic phrase-shaped dynamics;
- independent expression targets for four sections.

The first phrase contour is a symmetric, bounded arc: lower at phrase boundaries and strongest at the phrase centre. Its base dynamic and depth are configurable. This is an intentional first profile, not the only future phrasing shape.

The section expression values are separate from phrase dynamics. They are intended to feed the engine's section/part CC11 path through the integration adapter. CC2 remains a player/instrument excitation control and is not overwritten by the conductor.

## Event safety

`orch_conductor_apply_event()` scales NOTE_ON velocity by the current phrase dynamic cue. It leaves pitch, target frame, musical tick, duration, note IDs, source IDs and parent IDs unchanged. It does not alter NOTE_OFF events.

The conductor does not apply timing offsets in this first pass. That avoids reordering events or damaging note-on/note-off ownership before the canonical scheduler and hardware timing budget are fully established.

## Profile-aware timbre response

CC74 is interpreted through a fixed sensitivity coefficient for each model profile. Strings use a restrained morph, woodwinds respond more strongly, brass profiles have a wider opening range, and percussion is set to zero because its transient/modal path has no secondary wavetable. The coefficient is applied only when a note is created or when CC74 changes; no per-sample lookup or additional per-voice storage is required. Neutral CC74 (64) preserves the register-seam baseline exactly. CC11 expression and CC2 excitation remain independent.

## Control-rate contract

- Call `orch_conductor_update()` from the bounded control/event scheduler when musical position changes.
- Do not call it per audio sample.
- The module has fixed-size state and no heap allocation.
- The audio renderer consumes already-resolved event/control values.
- The integration layer must smooth expression changes before applying them to active voices if the engine's control path requires smoothing.

## Next stages

1. Add explicit user phrase cues (phrase start, peak, release) without changing source notes.
2. Add family-aware articulation intent as metadata, leaving the articulation engine responsible for capability checks.
3. Add section balance and conductor dynamic presets.
4. Add tempo-map/bar-position integration from the canonical scheduler.
5. Consider bounded ensemble timing compensation only after note-off pairing and worst-case event-order tests exist.
6. Connect the cue to the six-page UI: HOME shows beat/downbeat and section activity; PERFORMANCE edits dynamics/phrase intensity and section expression.

## Acceptance

The host test verifies deterministic phrase contour, beat/bar cues, independent section expression, and event identity/pitch/timing integrity. It does not measure target CPU, FM1 audio deadlines, or audible ensemble quality.


## Engine connection — first integration adapter

The portable bridge is implemented in:

- `firmware/include/orch_performance.h`
- `firmware/src/orch_performance.c`
- `tests/test_orch_performance.c`

The adapter owns the conductor state/config and maps each engine part to one of four sections. Its default map groups parts 0–1 as strings, 2–3 as woodwinds, 4–5 as brass and 6–7 as percussion. This is a safe default only; the instrument/scene layer can override it with `orch_performance_set_part_section()`.

At each control/event tick, `orch_performance_update()`:
1. calculates the conductor cue;
2. applies each section's CC11 value to every part mapped to that section using the engine's existing `orch_engine_control_change()` API;
3. only sends a section update when its target changes (or on first initialization).

Before a newly-created event is inserted into the scheduler, call `orch_performance_prepare_event()` exactly once. It assigns the event's section from its part mapping and applies phrase dynamics to NOTE_ON velocity. It leaves NOTE_OFF velocity and all note identity/timing fields unchanged. Invalid part IDs are rejected.

This closes the first conductor-to-engine control path without direct writes to engine internals. CC2 remains untouched. The current engine applies CC11 immediately to active voices; a smoothed expression ramp is a follow-up because it requires a deliberate control-rate ramp contract in the engine. The adapter does not replace the still-needed bounded event queue, duration-to-NOTE_OFF scheduler or tempo-map integration.

The host test verifies section mapping, active-voice CC11 updates, event section tagging, phrase velocity shaping and note-off integrity. It is not an FM1 target or hardware test.
