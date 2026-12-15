# Tonnetz sequencer + ARP articulation architecture

## The musical roles

This is not two conventional sequencers running side by side.

- **Tonnetz is the generative composition sequencer.** It owns the user-directed harmonic path, chord transformations, voice-leading and the synchronized note intents for the ensemble.
- **ARP is the articulation and ornament engine.** It receives Tonnetz note intents and interprets them as instrument-appropriate legato, détaché, staccato, spiccato, trill, turn, grace-note or tremolo behavior. It does not run an independent arpeggio clock or choose a competing note order in ORCH mode.
- **Orchestration** assigns the generated voices to parts, sections and instrument/player profiles.
- **LOGIC / modulation matrix** connects musical context to performance parameters without silently changing the Tonnetz composition.
- **Conductor / player models** coordinate phrasing, dynamics and cohesion. They do not compose, reharmonize or autonomously rewrite the user's Tonnetz path.

The user chooses the initial harmony, transformation path, lane roles, registers, rhythm, density and expressive permissions. Tonnetz output is therefore a user-directed composition source, not autonomous conductor behavior.

## Tonnetz model

The first portable implementation uses the neo-Riemannian triad neighborhood:

- **P (Parallel):** major/minor quality changes while the root remains fixed.
- **L (Leading-tone exchange):** major triad moves to its relative minor neighbor through the leading-tone exchange; the inverse rule is used from minor.
- **R (Relative):** major/minor relative transformation.
- **HOLD:** retain the current harmony.

Each sequence step explicitly stores its transform, velocity and gate. The default path is HOLD; there is no hidden random progression. A later UI may expose a graph editor, saved paths and constrained variation, but the engine accepts only the path the user selected.

Four fixed lanes initially represent bass, tenor, alto and soprano. Each lane has its own part assignment and MIDI register. A bounded candidate search selects chord tones in each lane's register while minimizing movement from that lane's previous pitch and avoiding voice crossing. The same step is emitted to all enabled lanes so the ensemble follows one harmonic structure.

The sequencer emits **note intents**, not final audio events. Each intent includes source identity, note identity, absolute frame, musical tick, velocity, part, lane, and intended duration in frames/ticks.

## ARP articulation model

ARP receives one Tonnetz note intent and creates a bounded, time-ordered performance event list. The principal source note remains traceable; generated subevents carry `parent_event_id` pointing to the Tonnetz source event.

- **Legato / détaché:** articulation metadata on the principal note.
- **Staccato / spiccato:** a shorter release gate while retaining the source duration intent.
- **Trill / turn:** bounded subdivisions within the source note's duration.
- **Grace note:** a short approach note followed by the principal note within the same phrase duration.
- **Tremolo:** repeated attacks inside the source note's duration.

Ornaments are opt-in. The default configuration has zero ornament probability and density. A fixed hash of source identity and context makes a chosen articulation deterministic for a replay. Instrument-family capability masks prevent unsupported articulations (for example, percussion does not receive a bowed-string trill model).

The first implementation is a scheduling layer, not a finished acoustic articulation model. The instrument DSP must later translate articulation tags into bow, breath, reed, lip, hammer, pluck or percussion excitation.

## LOGIC and modulation matrix

The matrix is the bridge between Tonnetz composition and ARP/player performance. Initial source signals exposed by the Tonnetz engine:

- Tonnetz distance (root/neighbor movement);
- harmonic tension (P/L/R transition character);
- voice movement (average per-lane pitch movement);
- phrase position and lane activity.

Useful destinations include:

- Tonnetz distance -> ornament density;
- harmonic tension -> vibrato depth or rate;
- voice movement -> portamento/transition amount;
- ARP probability -> ornament selection probability;
- ARP articulation -> player excitation / envelope behavior;
- lane activity -> section expression and divisi.

These are modulation links, not hidden composition edits. A matrix route may alter the intensity or probability of an enabled articulation; it must not change the Tonnetz path, chord identity, principal pitch or source duration.

## Event ownership and scheduling

Tonnetz note IDs occupy a reserved range distinct from legacy keyboard/MIDI note IDs; ARP-generated subevents occupy a second reserved range. Every note-on has a matching note-off with the same note ID, part and event identity. Every ARP subevent references its Tonnetz parent through `parent_event_id`.

The Tonnetz module runs at event/control rate and returns note intents. ARP converts those intents into a sorted bounded event list. The sequence scheduler merges the four lane streams; the canonical timestamp min-heap then orders Tonnetz/ARP, live MIDI and external sequence events by target frame. The audio callback does no graph traversal, random selection, articulation planning or allocation.

A note's duration intent is explicit in the canonical event record. The ARP layer may articulate within that duration, but the parent Tonnetz event remains intact and inspectable.

## Implementation boundary

Implemented in the portable ORCH branch:
- deterministic P/L/R/HOLD Tonnetz transforms;
- four fixed register lanes with bounded voice-leading search;
- per-step velocity and gate;
- distance, tension and voice-movement metrics;
- instrument-family articulation capability masks;
- deterministic, opt-in articulation selection;
- legato/détaché metadata, staccato/spiccato gates, trill, turn, grace and tremolo event planning;
- parent-event traceability and reserved note-ID ranges;
- host tests for transforms, voicing, lane routing, timing and articulation output.

Still open:
- FM1 UI and controls for Tonnetz paths and ARP articulation;
- matrix source/destination wiring;
- a serialized event-ingress scheduler joining Tonnetz, live MIDI and external sequences;
- integration with instrument profiles and actual excitation DSP;
- end-to-end FM1 firmware build and hardware timing/audio validation.

The existing HAWK CHUA ARP/KARMA implementation remains the compatibility path outside ORCH mode. It must not be mistaken for the new Tonnetz-plus-articulation architecture.
