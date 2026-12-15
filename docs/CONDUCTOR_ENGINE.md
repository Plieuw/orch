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
