# Tonnetz, sequence and ARP — ORCH interpretation

This document interprets the existing architecture and host-test contracts. It is the musical specification for the first implementation pass; it does not claim that the FM1 integration or hardware performance is complete.

## 1. Tonnetz is the harmonic path

The Tonnetz is not a conventional chord picker and not a piano-roll sequencer. The user defines a path through harmonic relationships. A step selects a transformation:

- **P (Parallel):** major/minor change while retaining the tonic.
- **L (Leittonwechsel):** move to the relative transformation sharing two tones.
- **R (Relative):** move to the relative major/minor sharing two tones.
- **Hold:** retain the current harmony.

The current state is the path position (root pitch class and quality). The next step transforms that state; it does not independently select a new unrelated chord. The initial host contract demonstrates C major → C minor (P), then E minor (L), then G major (R).

## 2. Four musical lanes

Each Tonnetz position produces a four-note voicing, initially a compact triadic stack (root, third, fifth, octave). These are four source lanes, not four fixed synthesizer voices. The lane mask enables or disables lanes and each event carries its part/lane identity.

The first voicing implementation is deliberately deterministic. The next refinement should add continuity-aware inversion/voice-leading: preserve common tones, minimize movement, avoid crossings, and retain each lane's identity where possible. That refinement must not change the underlying P/L/R harmony.

## 3. Tonnetz sequencer

A sequence is an ordered path of Tonnetz operations plus per-step performance data:

- transformation (P/L/R/Hold);
- velocity/accent;
- gate length;
- enabled lanes;
- musical tick and audio-frame position.

A step emits note-on events with source IDs and note IDs. The shared event scheduler must derive matching note-offs from those identities and durations. Tempo changes alter frame scheduling, not the harmonic path. The current generator emits the note-on events with duration metadata; a downstream scheduler is responsible for guaranteed note-off delivery.

The sequence should later support phrase-length paths, repeat/variation, step probability, rests, lane-specific gates and human-directed transposition. Those are additions to the path model, not a generic 16-step drum sequencer.

## 4. ARP has two separate jobs

The existing orch_arp_articulate test contract is an **articulation/ornament transformer**. It passes a note through unchanged by default and can add opt-in instrument-appropriate behavior such as trill, legato or tremolo. Generated notes retain parent/source traceability, bounded timing and paired note IDs. Capabilities depend on instrument family; for example, the current contract allows percussion tremolo but not percussion trill.

A separate Tonnetz-aware arp-pattern layer is the intended design, but it is **not implemented in the current engine source**. The current `orch_arp.c` is an instrument-aware articulation/ornament transformer (legato, trill, tremolo and related behaviors); it does not yet order the four chord lanes as an arpeggio. Do not present ornament probability/density as if they were arp direction, rate or octave span. The missing pattern layer must consume the four Tonnetz lane events and support as-played, up, down, up/down and rotating order, bounded rate/gate/octave span, stable parent-event IDs and paired note-offs. It must not change the Tonnetz harmony. Keep it separate from ornament generation.

## 5. ORCH performance pipeline

Both sequence and arp output enter the same canonical event lifecycle as live MIDI:

Tonnetz path → four lane events → optional arp pattern → orchestration/divisi → player performance → articulation/ornament → allocator → instrument DSP

A user may bypass the arp pattern and play the four lanes directly. Ornament processing is independently optional. The conductor may shape phrasing and dynamics, but cannot silently reharmonize, transpose or delete source notes.

## 6. CPU and correctness rules

- Generate path and pattern events at control/event rate, never inside the audio sample loop.
- Use fixed-capacity buffers and deterministic state; no heap allocation in the audio callback.
- Preserve event ordering, note ownership and paired note-offs.
- Keep source event IDs and parent IDs through transformations.
- Bound maximum generated events per step and define overflow behavior.
- Prefer fewer notes or reduced ornament density over late events or broken note-offs.
- Measure worst-case event bursts and voice load on the FM1 before setting defaults.

## 7. Implementation status

The repository has first-pass P/L/R state transformation, four-lane event generation and an instrument-aware ornament transformer. The separate Tonnetz chord-arpeggiator pattern layer remains a required implementation task; it must not be conflated with `orch_arp_articulate()`. Host tests exercise the implemented contracts. The first voicing is intentionally simple and does not yet implement optimized voice-leading. A robust event queue/note-off scheduler, tempo-map integration and FM1 runtime integration remain follow-up work. Hardware polyphony and sound quality are not yet measured.
