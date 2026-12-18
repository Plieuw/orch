# ORCH sequence and ARP transport

The portable transport is the main/control-loop boundary between the Tonnetz
sequence, melodic chord-arpeggiator, parallel percussion generator and the bounded scheduler. It owns no audio
callback, sample processing, dynamic allocation or duplicate musical logic.

## Ownership

- SEQ / Tonnetz owns the harmonic path, step progression, lane voicing,
  velocity and gate.
- ARP owns traversal of the active chord: order, subdivision, octave span
  and gate. It never rewrites the Tonnetz root or P/L/R/HOLD path.
- Percussion owns fixed pattern tables and drum subdivisions; it never enters melodic ARP or Tonnetz pitch transformation.
- Scheduler owns timestamp ordering and note lifecycle delivery.
- Articulation / ornaments remain a separate downstream layer. This
  transport does not silently enable ornament probability or conflate
  articulation with chord ARP.

## Independent operation

The sequence-running and ARP-running flags are independent.

| SEQ | ARP | Result |
|---|---|---|
| Off | Off | Incoming chord events pass through unchanged |
| On | Off | Each clocked SEQ step schedules the Tonnetz chord |
| Off | On | Submitted held/input chord is traversed by ARP |
| On | On | Each new Tonnetz chord becomes the source material for ARP |

The platform clock calls the sequence-step function once per SEQ step.
When ARP is enabled, the configured number of ARP substeps is emitted from
that chord. When SEQ is stopped, the MIDI adapter may submit a current
1–4-note NOTE_ON chord.

## Parallel percussion

Bind an `orch_percussion_config_t` and `orch_percussion_state_t` with
`orch_transport_bind_percussion`. The same SEQ clock step then generates
Tonnetz/ARP events and percussion events into one fixed 56-event staging
buffer. The scheduler accepts or rejects the complete batch atomically.
Percussion uses its own 16-step pattern cursor, MIDI channel 10 metadata,
subdivision/gate/swing controls and explicit NOTE_OFF IDs. Empty percussion
steps are valid rests. Drum pitches are literal table values and are never
transposed or consumed by the melodic ARP.

## Bounded behavior and note safety

- Tonnetz chords are all-or-nothing (up to four lanes).
- ARP output is bounded to 16 steps / 32 events; percussion adds at most 24 events.
- All events enter the existing fixed 64-event scheduler as atomic batches.
- The transport snapshots Tonnetz, melodic ARP and percussion state before
  generation and restores all of them if the scheduler rejects the combined
  batch. A failed enqueue therefore cannot skip a harmonic or drum-pattern step.
- ARP emits explicit NOTE_OFF events with the same generated note IDs.
  Non-ARP chord NOTE_ON events use the scheduler's duration-generated release.
- MIDI and BLE input/output remain platform-owned and are not replaced here.

## FM1 adapter contract

1. Bind the UI sequence-running and ARP-running readback bytes to transport
   state, or mirror them in main-loop state.
2. Call the sequence-step function from the existing musical clock, passing
   absolute frame/tick and active SEQ step duration.
3. Keep ARP rate and gate in the ARP pattern config; choose the bounded
   substep count for each Tonnetz chord.
4. Feed a current held MIDI chord to the chord-submit function when SEQ is
   stopped and ARP is running.
5. Optionally bind percussion config/state; select the percussion engine part
   and map it to the percussion family/model profile in the FM1 adapter.
6. Dispatch due events through the performance scheduler so section/player
   allocation and matching NOTE_OFF ownership remain authoritative.

This is a portable host-tested boundary, not a claim that the FM1 hardware
clock, MIDI callback, BLE callback or LCD transport is already wired.

## Conductor-to-table connection

The platform may pass the latest control-rate conductor cue to transport with
`orch_transport_set_conductor_cue`. The transport copies the compact cue, so
the caller does not need to retain a pointer. Percussion table cells remain the
source of pitch, base velocity and offset; cue dynamics scale only emitted
attack velocity, with a small first-slot downbeat accent. No table lookup or
cue arithmetic is added to the audio sample loop. Passing a null cue restores
literal table velocity behavior. SEQ/ARP generation and their independent
run states are unchanged.

## The one musical clock (`orch_transport_advance`, December 2026)

The platform calls `orch_transport_advance(t, frame, frames, frames_per_tick_q8)` once per
audio block. The transport keeps its own tick (96 per quarter) and the frame of that tick,
and for every tick that falls inside the block it generates, sample-placed:

- **SEQ** (every `chord_ticks`, default 192 = a half note): the next Tonnetz chord, one note
  per active lane on that lane's part, held for the chord (step gate). This is the harmony.
  A cue from `orch_transport_cue_harmony()` (the chord the musician holds) makes that chord
  itself the next step and the path continues from it.
- **Percussion** (every sixteenth): step `(tick / 24) % 16` of the percussion table, so one
  table is one bar, independent of the chord length.
- **ARP** (every `arp_config->step_ticks`): one note of the ARP pattern on the ARP's own part
  (`orch_transport_set_arp_part`, default part 7), drawn from the current harmony: the last
  SEQ chord while the SEQ runs, otherwise the chord held on the keys
  (`orch_transport_set_live_chord`). Notes are folded by octaves into the ARP part's
  instrument register. The ARP never replaces the held harmony.

The older `orch_transport_sequence_step()` / `orch_transport_submit_chord()` remain for
callers that drive steps themselves.
