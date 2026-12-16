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

The sequence should later support phrase-length paths, repeat/variation, step probability, rests, lane-specific gates and human-directed transposition. Per-step articulation is now carried in the same event object as velocity and gate, so the performance engine receives the complete gesture without a parallel control stream. Those are additions to the path model, not a generic 16-step drum sequencer.

## 4. ARP has two separate jobs

The existing orch_arp_articulate test contract is an **articulation/ornament transformer**. It passes a note through unchanged by default and can add opt-in instrument-appropriate behavior such as trill, legato or tremolo. Generated notes retain parent/source traceability, bounded timing and paired note IDs. Capabilities depend on instrument family; for example, the current contract allows percussion tremolo but not percussion trill.

The FM1 integration now has a separate bounded Tonnetz chord-pattern layer in `firmware/src/orch_sequence.c`. It pitch-sorts the current active chord lanes, then schedules up, down, up/down, down/up or rotating order with 1–8 subdivisions per Tonnetz step, 5–100% gate and one/two-octave span. Each generated note has a paired note-off, a reserved ARP note/event identity and a parent reference to its Tonnetz chord tone. The pattern layer is separate from `orch_arp_articulate()`, which remains the instrument-aware ornament transformer (legato, trill, tremolo and related behaviors). Up/down patterns now traverse an up-and-back contour and advance octave only after a complete traversal; rotating patterns change their starting chord lane on each cycle, with optional octave movement. Pattern mode is enabled when the ARP page is active; leaving it disabled preserves the original sustained four-lane chord behavior.

## 5. ORCH performance pipeline

Both sequence and arp output enter the same canonical event lifecycle as live MIDI:

Tonnetz path (velocity + gate + articulation) → four lane events → optional ARP pattern (order + octave + gate) → ornament transformer → shared event adapter → allocator → instrument DSP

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

The repository has first-pass P/L/R state transformation, four-lane event generation and an instrument-aware ornament transformer. The FM1 integration also contains the separate Tonnetz chord-pattern arpeggiator; host tests cover its event count and subdivision timing as well as the ornament path. The canonical ORCH engine repository still treats FM1 integration as a separate port. The first voicing is intentionally simple and does not yet implement optimized voice-leading. A robust event queue/note-off scheduler, tempo-map integration and FM1 runtime integration remain follow-up work. Hardware polyphony and sound quality are not yet measured.


## 8. Event-to-instrument coupling

The canonical engine entry point is `orch_engine_apply_event()`. It consumes the same `orch_event_t` emitted by Tonnetz, sequence and ARP layers. Note-on events use the part's selected preset/tone model; note-off events retain note-ID ownership. Event articulation is applied to that note only, so a marcato or pizzicato ARP step does not rewrite other notes that are already sustaining in the same part.

Velocity now has two roles:
- the normal note-level amplitude;
- a precomputed second-scan rate and a small family-contour index displacement.

Soft attacks move through the second contour more slowly; stronger attacks move it faster and shift the contact/air/lip/pluck read point. CC2 remains the continuous instrument-specific gesture (bow energy, air, lip pressure or strike energy). The two controls therefore complement one another: velocity establishes the note's initial excitation, while CC2 can continuously reshape the active sound.

The engine adapter maps shared event articulation semantics to instrument articulations. A trill remains a sequence of alternating pitches; it is not misinterpreted as a new DSP mode. All mapping and scan-increment work occurs on note events, not in the sample loop.

## 9. CPU and lifecycle implications

- Tonnetz and ARP generators remain fixed-capacity, event-rate code.
- ARP note-on and note-off pairs keep the same note ID and source event ID.
- Parent event IDs survive pattern generation for traceability.
- The engine adapter does not allocate memory and does not add a per-sample branch for sequencer source.
- Event-level articulation is voice-local; the existing part-level articulation setter remains available for a deliberate whole-part change.
- The event queue/scheduler and target MIDI callback still need integration in the final FM1 firmware.



### Articulation and ornament are separate event dimensions

Every event now carries both `articulation` and `ornament`. The Tonnetz
step's articulation (for example marcato or pizzicato) is preserved while
the ARP adds a trill or tremolo ornament. Trill pitch alternation is already
encoded in generated note events; tremolo adds the existing scan shimmer.
The engine stores both values per voice, so a trill does not erase a marcato
accent and a tremolo does not replace a pizzicato/legato base gesture.


## 10. Percussion mode — MIDI channel 10

Selecting any percussion preset on a conductor part assigns that part to
zero-based MIDI channel 9 (human-facing MIDI channel 10). The conductor adds the percussion pattern as a parallel orchestral section.
The Tonnetz clock and step progression provide the shared musical timeline;
the percussion lane interprets each step as a rhythmic position while all
non-percussion Tonnetz lanes continue to play their pitched instruments.

Five fixed 16-step orchestral patterns are available:

- **Orchestral:** timpani and bass-drum punctuation with cymbal and snare
  responses.
- **March:** bass drum and cymbal accents with alternating snare strokes.
- **Timpani:** a rising/falling timpani register with a tam-tam opening accent.
- **Texture:** woodblock, tambourine and triangle details.
- **Roll:** continuous snare pattern with a rising velocity contour.

The generated pitches are channel-10 kit keys, not chromatic notes. Each key
is resolved through orch_drum_map_find() at note-on time, so bass drum,
snare, cymbal, timpani, triangle, tam-tam, tambourine and woodblock use their
own preset excitation profiles. The pitched percussion extensions remain
available on keys 82–86.

### ARP and sequence remain complementary

The sequence chooses the 16-step drum-pattern position and the orchestral
instrument hits for that position. The same step also continues to generate
pitched Tonnetz notes for every enabled non-percussion part. The melodic ARP
traverses those remaining chord lanes while the percussion ARP subdivides each
drum hit into a bounded roll/repetition within the same sequence step.
The ARP inherits the current hit's drum key and velocity; it does not sort
drum pitches, transpose them by octaves, or replace the sequence pattern.
With ARP disabled, the sequence plays the pattern hits directly.

The drum ARP uses the existing ARP step count (bounded to eight subdivisions
for percussion) and gate setting. Note IDs remain unique and note-off events
are paired through the same scheduler. Ornament processing is intentionally
not layered over percussion ARP repetitions, avoiding duplicate rolls and
keeping the two rhythmic layers predictable.

### CPU and boundaries

Pattern lookup is a small fixed table; no random generation, heap allocation,
new DSP voice type or per-sample processing is introduced. All drum events
are generated at sequence-step rate and enter the same 64-event conductor
queue. The channel-10 part assignment is exposed through
orch_conductor_get_part_midi_channel(). The external FM1 MIDI callback still
needs to pass its incoming channel-10 events into the conductor's part/event
adapter; host CI verifies the conductor behavior, not the physical FM1 MIDI
wiring or sound.


### Table-driven pattern data

The drum patterns are now data rather than special-case code. Each of the 16
steps stores up to three independent hits; each hit has its own MIDI kit key,
velocity and gate percentage. A zero key/velocity is an empty cell. The
scheduler reads the same compact structure for every pattern, so adding a
new orchestral groove does not require adding another branch to the audio or
event code.

This also makes accents and note lengths musical data:
- Orchestral hits have individually tuned timpani, bass-drum and cymbal
  velocities and gates.
- March has separate downbeat and backbeat strengths.
- Timpani uses a measured phrase with longer resonant gates.
- Texture uses quiet short percussion details and a stronger triangle pickup.
- Roll has a written crescendo and progressively shorter gates.

Pattern names are available through
orch_conductor_get_drum_pattern_name() for UI labels. Pattern lookup and
scheduling remain control/event-rate operations; there is no per-sample table
lookup.


### Drum ARP timing and accent coupling

The percussion ARP is a subdivision layer over each sequencer hit, not a
second independent drum pattern. Every subdivision stays on the same kit
key. Its interval is derived from the current sequence-step duration, so
changing sequence tempo automatically keeps the roll inside that step.

The final note length is the product of the pattern hit's gate and the ARP
gate. Thus a short woodblock hit remains short when repeated, while a longer
timpani or cymbal gate can retain more resonance. ARP mode shapes subdivision
velocity instead of pitch order: Up crescendos, Down decrescendos, Up-Down
swells, Rotate cycles accents, and As-Played keeps the table velocity flat.
With ARP disabled, the table's exact velocity and gate are used unchanged.

This keeps the hierarchy clear: the sequencer decides *what* and *when*;
the ARP decides *how that hit is subdivided and accented*. Every generated
sub-hit has its own paired note-off and unique note ID. The drum lane does
not inherit melodic octave movement or chord sorting.


## 11. Expanded orchestral ARP and percussion library

The chord ARP now offers ten named traversals, available to every pitched
instrument part. The pattern changes note order and register while preserving
the source chord, part ownership, parent IDs and paired note-offs:

- **As Played** — preserves incoming lane order.
- **Up / Down** — ascending or descending register.
- **Up-Down / Down-Up** — pendulum phrases in either direction.
- **Rotate** — shifts the starting lane on each cycle.
- **Pairs** — repeats each chord tone before advancing.
- **Octave Alternate** — alternates register on successive notes.
- **Converge** — alternates outer chord tones toward the middle.
- **Diverge** — starts in the middle and opens outward.

These are event-order patterns, not extra synthesis voices. They are usable
with strings, woodwinds, brass, plucked continuo, and pitched percussion.
The existing instrument-aware ornament layer remains independent, so an
orchestral part can combine a traversal with its own supported articulation
or ornament without replacing the base note identity.

The channel-10 percussion catalogue now contains sixteen table-driven
patterns: Orchestral, March, Timpani, Texture, Roll, Waltz, Ostinato,
Syncopated, Processional, Mallet, Bells, Timpani Cadence, Cymbal Swell,
Snare Rudiment, Chamber and Cinematic. Each pattern is a 16-step phrase
with up to three independent hits per step. Every hit stores its own kit
key, velocity and gate. Pattern lookup is fixed-table and event-rate only.

For percussion, the ARP is deliberately a rhythmic subdivision of each
selected hit rather than a pitch-order generator. It keeps the drum key
fixed, inherits the hit gate, and applies the selected traversal's accent
contour to repeated strokes. The sequence remains the phrase authority;
the ARP adds rolls, repeated strokes and dynamic shape inside that phrase.


### Simultaneous orchestral and percussion playback

A channel-10 percussion part no longer switches the entire conductor into
drum-only mode. The drum pattern is scheduled alongside the pitched Tonnetz
lanes. Only the lane whose part is assigned to channel 10 is removed from the
pitched chord; the remaining string, woodwind, brass or continuo parts keep
their normal ARP and instrument processing. The drum lane keeps its kit key,
table velocity and gate while the melodic ARP uses chord traversal. Both use
the same step clock and event queue, with independently paired note IDs.


## 12. Musical conductor: phrasing, ensemble coordination and register divisi

The conductor now has a phrase layer above the existing Tonnetz/sequence clock.
It is an interpreter of the current composition, not a second composer: it
does not add pitches, rewrite chord lanes, change Tonnetz transforms, or
insert extra rhythmic events. It shapes section expression (CC11) around the
sequence that is already present.

### Phrase arc

Phrase position is derived from the Tonnetz step index and a configurable
phrase length. The default phrase length is 16 sequence steps; callers can
change it with `orch_conductor_set_phrasing()` or bypass the layer entirely.
Measure position is tracked independently with a configurable number of
sequence steps per measure (`orch_conductor_set_meter()`; default four).
The conductor exposes `measure_index`, `measure_position`, `phrase_position`,
`phrase_start` and `phrase_end` in its state for the UI and later score-aware
coordination. This is deliberately step-based: the caller defines how its
sequence steps map to beats/measures; the conductor does not guess a time
signature from MIDI note data.
A bounded expression arc gathers energy through roughly the first two thirds
of the phrase and relaxes toward its close. Changes in the Tonnetz root or
mode raise a small, decaying tension value; stronger written step velocities
can add to that tension. The phrase state is updated once per sequence step,
not in the sample loop.

### Ensemble coordination

All enabled parts continue to receive their existing player and section
expression. The phrase gain is an additional multiplier, so the existing
CC11 controls remain meaningful and can still be changed live. Each family
has a restrained response profile:
- Strings follow a broad bow-like swell.
- Woodwinds lead the swell slightly, like a breath pickup.
- Brass reserve more weight for higher-tension moments.
- Harp and harpsichord remain comparatively even so their attacks stay clear.
- Percussion retains its written pattern velocities and gates; phrase shaping
  does not create new hits or alter the pattern.

### Register-aware divisi

When divisi is enabled, the incoming pitch is compared with the configured
range and center of each enabled player preset in that section. The closest
instrument is selected; pitches outside a player's playable range receive a
penalty. If two or more players are equally suitable, a small round-robin
tie-break keeps the workload distributed. Existing note-ID routing still
sends note-offs to the exact player that received the note-on.

This means high string notes naturally favor violin, middle notes viola or
cello, and low notes cello/contrabass according to the actual preset ranges.
The conductor does not transpose notes to force a fit. The selected part's
own expression, velocity scale, articulation and instrument model remain in
effect.

### Boundaries and verification

All phrase and divisi calculations are bounded control/event-rate work. No
heap allocation, additional voices, extra FX, or per-sample conductor logic
is introduced. The conductor continues to use the same event queue and
Tonnetz progression. Host tests cover phrase activation/bypass and pitch-led
string divisi; target FM1 timing, CPU headroom and musical listening tests
remain outstanding.


## 13. Phrase memory and orchestral response

The conductor now keeps a compact phrase-role state alongside phrase position.
The roles are Opening, Continuation, Response, Climax and Close. They are
heuristic performance cues derived only from the existing Tonnetz progression,
the current step velocity and the configured phrase boundary:

- **Opening** marks the first step of a phrase.
- **Continuation** is the default while the current material proceeds.
- **Response** marks a harmonic change in the latter half of a phrase.
- **Climax** is raised when the bounded phrase-tension value reaches its
  threshold (harmonic movement and strong written accents contribute).
- **Close** marks the configured final step of the phrase.

This is not score analysis: without explicit score metadata, a harmonic turn
cannot prove that the composition contains a true cadence, and a later
harmonic change is only a useful response cue. The UI can inspect
`phrase_role`, `phrase_peak_tension`, `phrase_harmonic_change` and
`previous_phrase_role` to show the conductor's current interpretation.

The ensemble reacts without changing notes or timing. Strings remain the
phrase anchor; woodwinds receive a small expression lift on a response cue;
brass reserve a little weight for the climax; plucked continuo stays even.
The same shared phrase clock drives all groups, so this is coordinated
orchestral phrasing rather than several competing schedulers. Percussion
patterns and their gates remain untouched.

Host tests exercise opening, continuation, climax and close transitions,
including a written Tonnetz harmonic change and strong accent. The response
cue is available for later score-aware refinement. No extra events, notes,
voices, FX, heap allocation or sample-loop work are added.


## 14. Phrase-to-phrase continuity memory

The conductor now carries a small amount of performance context across phrase
boundaries. It remembers the previous phrase's peak tension as a scalar
(`phrase_memory_tension`), not as a copy of its notes or chord path. At the
next phrase opening it classifies the transition:

- **Rest:** no meaningful tension was carried.
- **Release:** the previous phrase had some tension but did not reach the
  carried-tension threshold.
- **Carry:** a high-tension phrase continues without a new harmonic turn.
- **Turn:** the new phrase begins with a harmonic change but little prior
  tension.
- **Answer:** a high-tension phrase is followed by a new harmonic turn.

The new phrase still begins as Opening. The transition cue is a separate
performance dimension, so it does not overwrite the phrase-role classifier.
A small fraction of the previous peak seeds the new phrase's tension, then
the current phrase's own harmonic changes and written accents take over.

The ensemble uses that cue conservatively: strings can sustain a little more
energy when tension carries forward; woodwinds make a clearer early response
after an Answer; brass can join a carried or answered climax instead of
automatically withdrawing at every phrase boundary. A release or rest lets
the next phrase breathe. Harp/harpsichord retain their even support and
percussion keeps its authored pattern unchanged.

This is strictly performance memory. It never repeats, inserts, deletes or
transposes notes; it does not modify the Tonnetz path, ARP order, drum pattern,
gates or event timing. State is updated once per sequence step with fixed
integer operations. Host tests cover a high-tension phrase followed by a
harmonic turn at the next phrase opening. FM1 hardware listening and CPU
measurement remain outstanding.
