# ORCH percussion layer

Percussion is a parallel event source aligned to the shared SEQ step clock. It
does not enter Tonnetz chord construction or melodic chord-ARP traversal.

## Pattern model

Five fixed 16-step tables are provided: Orchestral, March, Timpani, Texture
and Roll. Each step has three bounded hit slots. `orch_percussion_set_hit` edits a selected
step/slot with a validated literal GM pitch, velocity and 1/16-step offset;
`orch_percussion_clear_hit` removes it. `orch_percussion_toggle_hit` gives the
FM1 input adapter a simple one-action add/remove gesture using a preset-aware
instrument for each of the three slots. The UI keeps its percussion step cursor
independent from the Tonnetz sequence cursor, so editing drum steps never moves
the harmonic selection. A hit contains a literal GM
percussion pitch, velocity and a 1/16-step offset; zero pitch means empty.

The drum-ARP density control repeats each active hit 1, 2 or 4 times inside
the current SEQ step. Gate and swing shape those subdivisions. This is a
rhythmic refinement layer, not melodic pitch traversal: pitches remain exactly
as defined by the percussion table.

## Event and resource contract

- Every event is tagged with one-based MIDI channel 10 and
  ORCH_EVENT_SOURCE_PERCUSSION.
- The configured part selects one of the eight ORCH engine parts; the FM1
  adapter maps that part to the percussion family/model profile.
- Every NOTE_ON has an explicit NOTE_OFF with the same unique note ID.
- Maximum output is 24 events per SEQ step (three hits x four subdivisions x
  two event types); all buffers are caller-owned and fixed-size.
- No heap allocation, DSP work, Tonnetz lookup or melodic ARP call occurs here.
- The scheduler can enqueue the returned events as one atomic batch. Natural
  percussion decay remains an instrument-model responsibility.

The module is portable and host-testable. The FM1 adapter still owns physical
MIDI routing, clock callbacks, part-family setup and BLE transport.

## Conductor integration

The table remains authoritative for percussion pitch, base velocity and offset.
When a conductor cue is bound to transport, its phrase-shaped dynamics scale
only the emitted NOTE_ON velocity. A downbeat adds a small accent to the first
hit slot. The stored table is never rewritten, and note timing, pitch, MIDI
channel, source IDs and paired NOTE_OFF identity remain unchanged. Without a
bound cue, the original literal table velocity is used.
