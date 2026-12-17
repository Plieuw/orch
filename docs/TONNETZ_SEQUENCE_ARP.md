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

Each Tonnetz position produces a four-note voicing, initially a compact triadic stack (root, third, fifth, octave). These are four source lanes, not four fixed synthesizer voices. The lane mask enables or disables lanes. Each lane has an explicit destination orchestra part (`lane_part`, 0..7), and generated events carry that destination in `event.part`. Defaults route lanes 0..3 to parts 0..3. Routing is many-to-one: multiple independent lanes may feed the same part, where that part's bounded virtual-player pool supplies divisi. The mapping is not inferred from selected UI part or lane index. Validate changes with `orch_tonnetz_set_lane_part()`; invalid lane/part values are rejected.

The voicing layer now uses four persistent orchestral registers: bass (MIDI 28–55), cello (36–67), viola (48–76) and violin (55–88). It searches chord tones inside each lane's range, favors the previous pitch to retain common tones and minimize movement, and enforces non-crossing order with a minimum three-semitone separation. The P/L/R harmony remains the source of truth; voice-leading only chooses octave/inversion placement. The first implementation is a bounded greedy search, not a global optimal solver. These are practical default ranges rather than hard limits for every real instrument preset. The Tonnetz config now exposes validated per-lane low/high/center overrides so an instrument preset can narrow or shift its playable register without changing the harmony engine. A future refinement can compare complete candidate voicings and optimize total ensemble movement.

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

A separate Tonnetz-aware arp-pattern layer now consumes the four Tonnetz lanes and schedules notes in as-played, up, down, up/down or rotating order. It has a rate, gate and bounded octave span, and carries each generated note's parent lane event ID. It does not change the Tonnetz harmony. Keep this pattern layer separate from ornament generation so a trill is not confused with an arpeggio.

## 5. ORCH performance pipeline

Both sequence and arp output enter the same canonical event lifecycle as live MIDI:

Tonnetz path → four lane events with explicit lane-to-part destinations → optional arp pattern → orchestration/divisi → player performance → articulation/ornament → allocator → instrument DSP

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

The repository now has first-pass P/L/R state transformation, four-lane event generation with continuity-aware register/inversion placement, a separate Tonnetz chord arpeggiator, and an instrument-aware ornament transformer. Host tests exercise lane ranges, non-crossing and stable HOLD voicings. A robust event queue/note-off scheduler, tempo-map integration and FM1 runtime integration remain follow-up work. Hardware polyphony and sound quality are not yet measured.


## Instrument preset roles and playable registers

Instrument presets carry orchestration metadata in addition to their sound-family,
envelope, pan and CC2 defaults. Each preset defines a practical MIDI register
(low, high and preferred centre) and a descriptive role such as low foundation,
inner harmony, counterline, upper melody, breathing line, brass support or
percussive accent.

Use `orch_preset_apply_tonnetz_range(config, lane, preset_id)` to copy a
preset's playable register into one Tonnetz lane. For a lane that is also being
assigned to a destination orchestra part, use
`orch_preset_route_tonnetz_lane(config, lane, part, preset_id)`: it validates
the lane and part first, then binds the lane to that part and applies the
preset's range and role as one configuration operation. Invalid arguments leave
the mapping unchanged.

`orch_preset_prepare_event()` now rejects NOTE_ON events outside the selected
preset's playable range instead of silently clamping or octave-folding them.
NOTE_OFF events pass unchanged, including their note ID and timing, so a preset
change cannot break an already sounding note's release. The current portable
contract is strict range enforcement; automatic conductor fallback to another
compatible instrument is a subsequent orchestration step, not yet claimed here.

This is deliberately separate from `orch_preset_apply()`: changing an
instrument's sound preset need not silently rewrite a global harmony
configuration. The caller decides when the part's Tonnetz lane should follow
the selected instrument.

The role field is orchestration metadata, not an autonomous composer. It does
not change P/L/R transforms, chord membership or Tonnetz harmony. It provides
a stable basis for later role-aware voicing and articulation decisions. The
range values are practical starting registers for the current FM1 instrument
profiles, not claims about the absolute limits of every real instrument.


### Role-aware chord voicing

Each Tonnetz lane carries a part role: bass foundation, cello counterline,
viola inner harmony and violin upper melody by default. Applying an instrument
preset to a lane sets both its practical register and its role. The voicing
search adds a deterministic chord-tone preference cost: foundation favors
the root, counterline the fifth, inner harmony the third/fifth, and upper
melody the third/fifth. Register, continuity, chord membership and
non-crossing constraints remain active.

These are soft preferences within the chord already selected by P/L/R. The
system does not add outside notes, rewrite the Tonnetz path or autonomously
compose a counter-melody.
