# Tonnetz sequencing and ARP articulation

The modern ORCH architecture does not treat ARP and SEQ as two competing note generators.

- Tonnetz is the user-directed generative composition sequencer: harmonic path, chord transformations and ensemble voice-leading.
- ARP is the articulation/ornament layer: legato, détaché, staccato, spiccato, trills, turns, grace notes and tremolo.
- Orchestration maps Tonnetz lanes to instrument parts and players.
- LOGIC/modulation matrix routes Tonnetz distance, harmonic tension, voice movement and ARP probability to performance destinations.

See [TONNETZ_ARP_CONCEPT.md](TONNETZ_ARP_CONCEPT.md) for the full design and [EVENT_MODEL.md](EVENT_MODEL.md) for the shared event contract.

## Timing and ownership

Tonnetz emits note intents with absolute target frame, musical tick, source-event identity, note identity, part/lane, velocity and intended duration. ARP converts each intent into a bounded sorted event list. Principal notes remain traceable; ornament subevents point back to their Tonnetz parent through `parent_event_id`.

The single ingress scheduler must merge Tonnetz/ARP output with live MIDI and external sequence input before the canonical audio queue. The audio callback only consumes already ordered events.

## Preserved source behavior

- Existing HAWK CHUA ARP and KARMA/SEQ remain available as the compatibility path outside ORCH mode.
- Existing MIDI clock, swing, gate, latch and MIDI output behavior must not be silently changed by the new ORCH path.
- In ORCH mode, the Tonnetz sequencer owns the harmonic progression and ARP is not a second independent arpeggiator.
- The conductor and modulation matrix may shape performance, but cannot silently rewrite the user-selected Tonnetz path or principal note pitches.

## Implementation status

The portable ORCH branch now contains deterministic P/L/R/HOLD Tonnetz transformations, four register lanes, bounded voice-leading, source duration metadata, and the context-aware ARP articulation planner. The planner supports opt-in legato/détaché/staccato/spiccato/trill/turn/grace/tremolo behavior with instrument-family capability masks and parent-event traceability.

Still required: matrix wiring, user controls, serialized ingress integration, FM1 build validation, and physical audio/CPU/DMA testing. The existing HAWK CHUA compatibility path is not yet fully replaced by this ORCH architecture.
