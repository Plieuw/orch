# ORCH sequence and ARP transport

The portable transport is the main/control-loop boundary between the Tonnetz
sequence, the chord-arpeggiator and the bounded scheduler. It owns no audio
callback, sample processing, dynamic allocation or duplicate musical logic.

## Ownership

- SEQ / Tonnetz owns the harmonic path, step progression, lane voicing,
  velocity and gate.
- ARP owns traversal of the active chord: order, subdivision, octave span
  and gate. It never rewrites the Tonnetz root or P/L/R/HOLD path.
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

## Bounded behavior and note safety

- Tonnetz chords are all-or-nothing (up to four lanes).
- ARP output is bounded to 16 steps / 32 events.
- All events enter the existing fixed 64-event scheduler as atomic batches.
- The transport snapshots Tonnetz / ARP cursors before generation and restores
  them if the scheduler rejects the batch. A failed enqueue therefore does
  not skip a harmonic step or silently advance ARP traversal.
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
5. Dispatch due events through the performance scheduler so section/player
   allocation and matching NOTE_OFF ownership remain authoritative.

This is a portable host-tested boundary, not a claim that the FM1 hardware
clock, MIDI callback, BLE callback or LCD transport is already wired.
