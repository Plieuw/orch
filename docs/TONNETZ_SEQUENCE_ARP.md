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

The FM1 integration now has a separate bounded Tonnetz chord-pattern layer in `firmware/src/orch_sequence.c`. It pitch-sorts the current active chord lanes, then schedules up, down, up/down, down/up or rotating order with 1–8 subdivisions per Tonnetz step, 5–100% gate and one/two-octave span. Each generated note has a paired note-off, a reserved ARP note/event identity and a parent reference to its Tonnetz chord tone. The pattern layer is separate from `orch_arp_articulate()`, which remains the instrument-aware ornament transformer (legato, trill, tremolo and related behaviors). Pattern mode is enabled when the ARP page is active; leaving it disabled preserves the original sustained four-lane chord behavior.

## 5. ORCH performance pipeline

Both sequence and arp output enter the same canonical event lifecycle as live MIDI:

Tonnetz path → four lane events with explicit lane-to-part destinations → optional arp pattern → orchestration/divisi → player performance → articulation/ornament → allocator → instrument DSP

A user may bypass the arp pattern and play the four lanes directly. Ornament processing is independently optional. The conductor may shape phrasing and dynamics, but cannot silently reharmonize, transpose or delete source notes.

## Preset-specific ARP voicing

The shared transport now consumes each bound preset's four-cell `arp_order` and `octave_lift` profile. For every orchestra part independently, each generated ARP note selects an existing tone from the current Tonnetz chord, sorted by pitch; the selected tone becomes the ARP note's parent. This changes neither the chord itself nor the Tonnetz progression. An optional octave lift is applied only when the lifted pitch remains within both MIDI range and the selected preset's playable register. If no eligible chord tone or legal lift exists, the original generated pitch is retained rather than clamped or transposed to an unrelated note. The paired NOTE_OFF receives the same final pitch and parent identity, and its release deadline continues to follow the shaped gate. The four-cell profile is phase-rotated by the conductor phrase cell, while each part keeps its own bounded ARP phrase cursor. No new audio tables, heap allocation, per-voice storage or sample-loop work is introduced.

## Per-part preset phrasing in the shared transport

The transport can bind an instrument preset to each destination orchestra part with
`orch_transport_set_part_preset()`. During a generated SEQ/ARP batch, it applies
the preset's immutable phrase profile after conductor dynamics: SEQ and ARP use
their own velocity, gate and accent values, selected from the current conductor
phrase cell (four cells across the phrase). Parts without a bound preset retain
their original event values. Percussion is generated on its independent path and
is not passed through melodic preset phrasing.

ARP patterns contain explicit NOTE_ON/NOTE_OFF pairs. When a preset changes an
ARP NOTE_ON gate, the transport finds its NOTE_OFF by immutable note ID and moves
its release deadline to the new NOTE_ON duration. Pitch, event identity, parent
identity and note ownership remain unchanged. This pairing adjustment is required
to avoid stale releases after articulation shaping. The shaping runs only while
building event batches; it adds no audio-loop work, heap allocation or DSP state.
The platform adapter should bind the active preset whenever a part's instrument
selection changes.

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
preset's playable register into one Tonnetz lane. This is deliberately separate
from `orch_preset_apply()`: changing an instrument's sound preset need not
silently rewrite a global harmony configuration. The caller decides when the
part's Tonnetz lane should follow the selected instrument.

The role field is orchestration metadata, not an autonomous composer. It does
not change P/L/R transforms, chord membership or Tonnetz harmony. It provides
a stable basis for later role-aware voicing and articulation decisions. The
range values are practical starting registers for the current FM1 instrument
profiles, not claims about the absolute limits of every real instrument.


### Conductor-aware divisi allocation

The performance allocator uses the latest conductor cue as a bounded soft preference when more than one compatible orchestra part has a free player. Around phrase centre it favours upper melody and breathing-line roles; at phrase edges it favours low foundation and inner support; on a downbeat it gives the foundation role priority. Pitch/register compatibility and free-player availability remain hard requirements, and distance from each part's preferred register remains part of the score. The requested part remains the default unless another compatible seat has a materially better phrase-role fit. The selected part and player are stored against the immutable note ID, so NOTE_OFF returns to the actual NOTE_ON owner even if the conductor cue changes in between. The allocator does not generate notes, transpose pitches, alter Tonnetz harmony or change event timing. Percussion events are pinned to their configured percussion part and never participate in melodic divisi fallback. The score is evaluated only at event dispatch, with a fixed scan of at most eight parts and 32 player slots; it adds no audio sample-loop work or dynamic memory.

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


## Strict register and atomic voice-leading behavior

A generated NOTE_ON is valid only when its pitch is both a chord tone and inside
the lane's configured instrument register. If an enabled lane has no legal
chord tone after non-crossing constraints are applied, the generator rejects
the entire step. It does not substitute the lane centre, clamp to a boundary,
or silently transpose an impossible note. The Tonnetz state (harmonic step,
previous voicing and event/note ID counters) is committed only when every
enabled lane can be voiced, so a rejected step can be retried after the
orchestration or register configuration is corrected.

`orch_preset_prepare_event()` applies the same strict rule to preset NOTE_ON
events: pitches outside the selected instrument preset's playable range are
rejected before scheduling. This helper is a preparation-stage contract and
must be called by the platform/event adapter for events that use preset
articulation. NOTE_OFF events bypass pitch-range checks and remain paired by
their original note ID; a later preset change cannot invalidate a release.
The performance allocator now provides bounded cross-part fallback when each
part has been configured with its instrument register descriptor.


## Compatible-part fallback and note ownership

At event dispatch, the performance allocator first tries the Tonnetz lane's
requested orchestra part. Each part can declare a playable MIDI range, a
preferred register centre and a musical role with
`orch_performance_set_part_register()`. If the requested part cannot play the
pitch or its bounded player pool is full, the allocator searches the other
configured parts for a free player whose register contains the pitch. It
prefers the closest register centre, with a small role-continuity preference;
ties are deterministic by part index. The search is bounded by eight parts
and 32 player slots and runs at event dispatch, not per audio sample.

The allocator records the actual part/player against the immutable note ID.
Consequently a later NOTE_OFF can still arrive carrying the original lane's
requested part: ownership is recovered by note ID and the release is sent to
the actual NOTE_ON part/player. A preset/range change during a held note does
not reroute its release. If no compatible part has capacity, the NOTE_ON is
rejected and counted; it is never transposed or clamped to force a match.

Part register metadata defaults to the full MIDI range until the platform
adapter configures it from the selected instrument presets. This keeps the
portable allocator backwards-compatible, but strict per-instrument fallback
is only active after those register descriptors are populated.


`orch_performance_apply_preset(performance, part, preset_id)` copies the
selected preset's playable low/high/centre and musical role directly into the
part allocator. The platform adapter should call this alongside
`orch_preset_apply(engine, part, preset_id)` when a part's instrument changes.
This keeps synthesis profile setup and orchestral routing metadata in sync,
without coupling the audio sample loop to preset lookup.


## ARP octave/register safety

ARP octave expansion never clamps an out-of-range pitch to MIDI 127. The
pattern generator builds against a local copy of its cursor and note/event ID
state; if any generated octave exceeds the MIDI pitch domain, it rejects the
whole pattern batch and leaves the caller's state unchanged. The transport
already rolls back the shared Tonnetz/ARP/percussion state when the scheduler
rejects a combined batch. The platform should still configure each part's
actual preset range so the performance allocator can route legal pitches to
compatible players or reject them when no player can perform them.


## One-call lane/preset binding

Use `orch_performance_bind_lane_preset(performance, tonnetz, lane, part,
preset_id)` when assigning an instrument to a Tonnetz lane. The helper copies
the preset's low/high/centre register and musical role into both the lane's
voicing constraints and the destination part's event allocator, and records
the lane-to-part destination. This prevents a lane from generating notes in
one register while its destination allocator assumes another. Invalid lane,
part, or preset inputs are rejected before either structure is changed.

## UI-to-conductor and preset/register coherence

The HOME preset control updates the selected orchestra part's allocator register
and role, then updates every Tonnetz lane already routed to that part. It does
not rewrite lane-to-part routing. This keeps the conductor's player allocation
and the SEQ voicing constraints aligned even when several lanes feed one part.

On PERFORMANCE, encoder 1 edits the selected part's section-expression target
(the conductor's CC11 source), rather than writing a transient part CC11 value
that the next conductor tick would overwrite. The display reports that section
target. Encoder 2 remains per-part excitation (CC2); encoders 3 and 4 retain
phrase depth and base dynamics. SEQ and ARP remain separate run controls and
separate pages while sharing the transport clock and Tonnetz context.

## Live conductor cue feedback

The performance adapter retains the latest control-rate conductor cue. The UI
snapshot exposes beat phase, phrase phase, phrase-shaped dynamics, downbeat and
beat-pulse state. PERFORMANCE uses the phrase arc on the LCD and reserves four
additional logical LED values for phrase phase, beat phase, current dynamics
and beat pulse. This is read-only feedback: it does not add work to the audio
sample loop and does not change SEQ/ARP event timing or note content.


## Compact family ARP tables

The melodic ARP has three optional four-step family tables: strings, woodwinds
and brass. Each table contains only chord-tone indices and a small optional
octave lift. The current Tonnetz chord remains the sole pitch/harmony source;
the table cannot add chromatic notes, change the chord, alter SEQ steps or
rewrite lane routing. Generic as-played/up/down/up-down/rotate modes remain
available unchanged.

The tables are fixed read-only data in flash and are evaluated only when an
ARP event batch is generated. There is no allocation, generated table, sample-
loop lookup or extra audio state. An octave lift is suppressed when it exceeds
the configured octave span; any remaining MIDI overflow rejects the complete
batch without advancing cursor or note/event IDs. Every generated NOTE_ON
retains its Tonnetz parent event and its paired NOTE_OFF identity. Percussion
continues to use its own step tables and is not passed through melodic ARP
family tables.


## Per-step orchestral lane tables

Each Tonnetz step carries a four-bit `lane_mask` alongside its existing transformation, velocity and gate. The effective mask is the intersection of the global lane mask and the step mask. This lets a phrase thin or thicken the ensemble step by step while the same Tonnetz harmony remains authoritative. The selected lane can be enabled or disabled for the selected step from the SEQ page through the semantic `STEP_TOGGLE_SELECTED_LANE` control. At least one lane must remain enabled; an empty step is rejected rather than silently advancing harmonic state. The mask is one byte in each fixed step record and is evaluated only during event generation. It adds no audio-loop work or dynamic memory. Percussion remains a separate table and shares only the transport batch and conductor cue.


## Conductor dynamics across the musical tables

When a conductor cue is present, transport scales melodic SEQ/ARP NOTE_ON velocity after the Tonnetz and ARP tables have selected their notes. This changes performance intensity only: pitch, chord membership, step timing, gate, parent/source IDs, note IDs, and the stored table values remain unchanged. Paired NOTE_OFF events keep their identity and timing. Percussion uses its own cued table path and is not scaled a second time. Without a cue, melodic events retain their table velocity exactly. The operation is bounded by the fixed event batch and runs at event-generation time, never per audio sample.


## Family-aware conductor articulation

The performance adapter caches each part's instrument family when its preset is
applied. On melodic NOTE_ON events, strings receive a small downbeat emphasis
and a modest phrase-edge gate release; woodwinds receive a slightly shorter
phrase-edge gate; brass receives a restrained downbeat emphasis and a distinct
phrase-edge gate. Percussion NOTE_ON events bypass this melodic shaping.

This is a deterministic event-preparation operation, not a sample-loop effect.
It changes neither pitch nor Tonnetz harmony, event timing, note IDs, source IDs
or parent IDs. The family response is applied once by
`orch_performance_prepare_event()`; the platform must not call that function
twice for the same event. NOTE_OFF events remain untouched. The extra family
state is one byte per orchestra part, with no tables, heap allocation, extra
oscillators, filters or FX. These coefficients are initial orchestration
defaults and should be auditioned and profiled on the FM1 before being treated
as final musical tuning.


## Instrument-specific phrase and articulation tables

Every playable preset now has a compact immutable four-cell performance profile:
strings (including pizzicato), woodwinds, brass and orchestral percussion.
The profile provides separate SEQ and ARP velocity/gate responses, four
phrase-accent values, a four-cell ARP chord-tone order and optional octave-lift
flags. These are execution tables, not new harmony: the Tonnetz chord remains
the only pitch source, and the table cannot invent a pitch or alter step timing.

The event-rate adapter can read `orch_preset_phrase_profile()` for ARP order
and octave-lift choices, then call `orch_preset_shape_phrase_event()` on each
generated NOTE_ON before scheduling. The helper uses the ARP response for ARP
events and the SEQ response for other melodic generated events. It leaves
NOTE_OFF untouched, and never changes pitch, target frame, musical tick, source
IDs, parent IDs or note IDs. The caller should apply it exactly once; do not
stack it with another preset velocity/gate pass. Conductor dynamics remain a
separate multiplier and percussion's existing cued pattern path remains
independent.

All tables are fixed const data. Lookup and shaping occur at event-generation
time, not in the audio sample loop. There is no heap allocation, added DSP,
oscillator, wavetable, filter, buffer or FX. These are initial musical
coefficients for host validation and listening tests, not final hardware-tuned
values. The platform adapter must bind the active preset to each generated
event/lane before these profiles affect playback.


## Dual-table register morphing beyond strings

The same shared-phase second-table scan now covers woodwinds and brass, in
addition to bowed strings. Wind tables crossfade across the low/middle seam
(MIDI 44–51) and middle/high seam (72–79). Brass uses a profile-aware lower
seam (trumpet 56–63; horn, trombone and tuba 44–51) and a high seam (68–75).
The primary region boundaries are aligned so the blend reaches the adjacent
spectrum at the seam rather than switching abruptly.

The secondary pointer and 0..255 blend weight are selected once at NOTE_ON
and cached in the voice. The audio loop performs a second interpolation only
when that pointer is non-null; both scans share one phase, so this is spectral
morphing rather than detuning, chorus or an additional oscillator. Outside
overlap regions, existing single-table cost remains. Percussion keeps its
existing modal/noise path and does not receive an unnecessary second scan.

No wavetable data was added in this pass: it reuses existing low, middle and
high spectra. This adds only the already-reserved secondary pointer/weight
fields to wind and brass voices; no extra per-sample state, heap, FX or
oscillator. Host tests check representative wind/brass seam activation and
that a non-overlap brass note remains single-scan. Coefficients and seams
still require listening and FM1 target profiling.


## Phrase-driven timbral movement

The conductor now emits a restrained CC74 brightness target from the same
symmetric phrase arc used for expression: the phrase edges are warmer (about
48), the centre opens toward 96, and the next phrase returns to the edge value.
The performance adapter sends this target to every part in its assigned
section. The engine updates active voices at control rate by offsetting their
cached register-overlap wavetable blend; new notes inherit the current part
target. This only changes the balance between already-selected shared-phase
tables where a secondary table exists. It does not add tables, oscillators,
filters, modulation FX or per-sample calculations, and it cannot alter pitch,
harmony, note timing, gate, or note ownership. Percussion has no dual-table
morph and therefore ignores the timbral blend. The first-pass contour is a
musical starting point for listening tests, not a hardware-tuned final value.


## Per-lane voice history

Tonnetz continuity is tracked independently for each of the four lanes. A lane
uses its previous pitch only after that lane has successfully voiced at least
once. If a lane is introduced later by a global or per-step lane mask, its
first pitch is chosen around that instrument lane's configured register centre.
The state stores a four-bit voiced-lane mask; it does not allocate per-lane
objects or add sample-loop work. A rejected chord remains atomic, including
the lane-history mask, so a failed step cannot leave a partial voicing history.


## Preset changes and lane-history reset

When HOME changes an orchestra part's instrument preset, every Tonnetz lane
routed to that part receives the new playable register and has its previous
voice-leading anchor invalidated with `orch_tonnetz_reset_lane_history()`.
Its next note is therefore selected around the new instrument's register
centre, while unrelated lanes retain their own continuity. The reset changes
only control-rate voicing history; it does not stop held notes, change their
note IDs, alter the Tonnetz path, or affect the audio sample loop.


## Common-tone-first voice-leading

Tonnetz candidate scoring now prioritizes movement before role colour. Each
semitone of movement from that lane's own previous pitch (or configured
register centre on its first appearance) costs 16 points; the complete
role/chord-tone preference is bounded to 0..8 points. This means a preferred
root/third/fifth cannot pull a lane away from an available shared chord tone
for a small scoring advantage. Role remains a deterministic colour choice
when candidates are close in movement cost. Existing register, chord-membership,
non-crossing and atomic-rejection rules remain hard constraints. The bounded
search and state size are unchanged; this is event-generation arithmetic only.


### Phrase-stable conductor divisi routing

Melodic divisi now remembers the selected destination part per requested source
part and conductor phrase. Within the same phrase, a bounded continuity bonus
discourages note-to-note switching between instrument groups as phrase phase
and role preferences evolve. At a phrase boundary the previous preference
expires and the conductor can select a new compatible destination. The phrase
identity is derived from the latest musical tick divided by the configured
phrase length (ticks per quarter multiplied by phrase beats).

The route cache is fixed-size (one destination and phrase index per source
part). It is updated only after a NOTE_ON has found a compatible part and free
player. Pitch range and player availability remain hard constraints: if the
remembered destination cannot play the note or has no free player, the
allocator searches other compatible parts. NOTE_OFF still resolves solely by
immutable note ID to the actual NOTE_ON owner. Percussion remains pinned to
its requested part and neither reads nor updates melodic route memory.

This adds bounded event-dispatch arithmetic and a small fixed control-state
array; it does not change note pitch, timing, harmony, SEQ/ARP transport,
audio-loop work, heap use, or DSP. Host tests cover within-phrase stability,
phrase-boundary reevaluation, note-off ownership and percussion pinning.


## Divisi and Tonnetz coherence on orchestration changes

Phrase-scoped divisi memory is invalidated when a part's playable register or
musical role changes, including preset application. This prevents a previous
phrase's destination choice from surviving a change in the instrument's
register/role while Tonnetz lane history is being reset to the new instrument.
The explicit `orch_performance_reset_divisi_route()` API is also available to
the adapter when it changes lane-to-part routing independently of a preset.
Invalid inputs are rejected without changing route state. Held-note ownership
is not touched: active NOTE_OFF events still resolve through their immutable
note IDs. The reset is control/event state only and adds no audio-loop work.


### Destination-aware divisi invalidation

A part's preset/register/role or player-pool change now invalidates not only
the route cache keyed by that part as a source, but also every cached route
whose destination is that part. This closes the reverse dependency: another
source may have been routed into the instrument whose register or capacity
just changed. The next NOTE_ON reevaluates that route against the new
instrument descriptor and available player pool. Active note ownership is
untouched, so held notes still release to their original NOTE_ON destination.
The scan is bounded to the eight fixed orchestra parts and runs only during
configuration changes; it adds no audio-loop work or dynamic memory.


### Soft divisi continuity across phrase boundaries

At the first NOTE_ON of the immediately following conductor phrase, the
previous destination receives a small one-time continuity preference. This
prevents an otherwise equivalent route from flipping solely because the
phrase index changed. The preference is deliberately much weaker than the
within-phrase continuity bonus, so a meaningful new phrase role from the
conductor can still select another compatible instrument group. After the
first new-phrase event, the normal stronger within-phrase memory takes over.
Pitch range and free-player availability remain hard constraints; percussion
remains pinned, and NOTE_OFF ownership remains note-ID based. The comparison
also guards the 32-bit phrase counter boundary.


## UI lane assignment and preset coherence

The semantic SEQ control for assigning the selected Tonnetz lane to the
selected orchestra part uses `orch_performance_bind_lane_preset()` with that
part's active UI preset. The assignment therefore updates the lane's playable
register and musical role together with its destination part and performance
allocator descriptor. It also invalidates the destination's stale divisi
routes and resets the changed lane's previous-pitch anchor. If the old source
part is no longer used by any Tonnetz lane, its source-keyed divisi route is
invalidated too; routes for an old part still used by another lane are kept.
Repeating an assignment to the already-selected part is a no-op, preserving
voice-leading history. This is a control-event operation only; active notes
remain owned by their original NOTE_ON destination and release by note ID.


## Conductor-coloured Tonnetz voice-leading

The transport passes its latest conductor cue into the Tonnetz event generator.
The cue applies only a small bounded preference among already-legal chord
tones: downbeats can favour the root, phrase edges can reinforce the
foundation, and the phrase centre can open upper/breathing/brass lines toward
the third or fifth. These are colour preferences, not new harmony or a
conductor-authored melody.

Each semitone of movement still costs 16 points. Existing role colour is
bounded to 0..8 and the conductor bonus to 0..4, so conductor phrasing cannot
pull a lane away from a closer shared chord tone merely for a phrase accent.
Instrument register, chord membership, lane ordering, atomic rejection,
note IDs and event timing remain unchanged. The old
`orch_tonnetz_next_step()` API remains as a compatibility wrapper with no
conductor cue; the shared transport uses the cued entry point. This adds only
bounded event-generation arithmetic, no state, heap, DSP or audio-loop work.
