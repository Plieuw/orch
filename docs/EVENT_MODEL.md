# ORCH canonical event model (M1)

## Purpose
All musical sources enter one event vocabulary. Live keys, MIDI, Tonnetz, user sequences, external sequencers, ARP and SEQ are sources, not separate instrument engines. Orchestration and performance enrich metadata; they do not silently rewrite the composition.

## Event record
`firmware/include/orch_event.h` defines a fixed-size event with:
- `target_frame`: absolute audio-frame deadline resolved from the musical clock before rendering;
- `musical_tick`: optional source timeline position for tempo-map and phrase reasoning;
- `source_event_id` and `note_id`: traceability and note ownership, including overlapping same-pitch notes;
- event type and source identity;
- pitch, velocity, channel and part;
- section and player routing;
- articulation, controller/value and priority metadata.

Zero-valued musical metadata means unavailable; downstream code must not invent it. Derived ornaments receive their own event identity in the articulation layer; the principal source note remains intact.

## Timing and ordering
The queue is a bounded fixed-storage SPSC ring. A single ingress scheduler merges source streams and submits events in nondecreasing `target_frame` order. Equal-frame events retain submission order. The audio side only pops due events. Frame comparisons are wrap-safe when no event is more than 2^31-1 frames into the future.

The queue rejects out-of-order submissions rather than sorting or allocating in the real-time path. The ingress scheduler performs merging outside audio rendering. Multiple MIDI/ARP/SEQ producers must be serialized before calling the queue.

## Overflow policy
Optional note-ons and noncritical events are rejected when full and increment the overflow counter. A note-off or all-off request that cannot enter the ring raises a pending all-off latch; the consumer emits this fail-safe event at its next poll. It may release more voices than requested, but prevents saturation from leaving notes held indefinitely. Normal note-offs retain their target frame and ownership token.

The pending latch is not a substitute for normal queue capacity. Profile dense ARP/SEQ and live MIDI workloads; if overflow is frequent, increase capacity or improve ingress scheduling rather than weakening note lifecycle guarantees.

## Real-time contract
- No heap allocation, blocking mutex, file I/O or logging in the audio callback.
- Queue storage is statically allocated by its owner.
- Audio-side pop is constant time.
- Tempo conversion, stream merging, phrase analysis and event generation happen outside the callback.
- The conductor may add bounded performance metadata and timing intent, but may not create, delete, transpose or reharmonize principal notes.
- Player and articulation layers preserve source identity and note-off ownership.

## Integration boundary
This module establishes the M1 event contract and is host-tested independently. The current prototype's `orch_enqueue_note_on/off()` path has not yet been migrated to this event record; the platform adapter and renderer must be connected in a subsequent step. This is not yet the active FM1 event path.
