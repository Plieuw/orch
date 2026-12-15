# ORCH canonical event model (M1)

## Purpose
All musical sources enter one event vocabulary. Live keys, MIDI, Tonnetz, user sequences, external sequencers, ARP and SEQ are sources, not separate instrument engines. Orchestration and performance enrich metadata; they do not silently rewrite the composition.

## Event record
`firmware/include/orch_event.h` defines a fixed-size event with:
- `target_frame`: absolute audio-frame deadline resolved from the musical clock before rendering;
- `musical_tick`: optional source timeline position for tempo-map and phrase reasoning;
- `source_event_id`, `parent_event_id` and `note_id`: traceability, ornament-parent linkage and note ownership, including overlapping same-pitch notes;
- `duration_frames` and `duration_ticks`: explicit source duration intent, preserved through the articulation planner;
- event type and source identity;
- pitch, velocity, channel and part;
- section and player routing;
- articulation, controller/value and priority metadata.

Zero-valued musical metadata means unavailable; downstream code must not invent it. Derived ornaments receive their own event identity in the articulation layer; the principal source note remains intact.

## Timing and ordering
The queue is a bounded fixed-storage SPSC ring. A single ingress scheduler merges source streams and submits events in nondecreasing `target_frame` order. Equal-frame events retain submission order. The audio side only pops due events. Frame comparisons are wrap-safe when no event is more than 2^31-1 frames into the future.

The queue rejects out-of-order submissions rather than sorting or allocating in the real-time path. Tonnetz emits note intents with duration metadata; ARP expands each intent into a bounded, sorted note-on/off event list before ingress. Ornament events retain the parent Tonnetz event ID. The ingress scheduler performs merging outside audio rendering. Multiple MIDI/ARP/SEQ producers must be serialized before calling the queue. The current FM1 integration keeps enqueue and render on the same audio core and uses the compiler-ordering barrier pattern already used by HAWK CHUA's `RING_PUBLISH()`. This is not a cross-core synchronization contract. If event production is moved to the optional second core, add and test a target-specific atomic/fence mechanism before enabling that topology.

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

The canonical event record and queue now drive the standalone ORCH prototype renderer. Portable Tonnetz and ARP articulation modules now generate note intents and performance event lists outside the audio callback. Note-on and note-off events are applied at their absolute target frame during rendering, and legacy note APIs are adapters that create canonical events. Control and articulation events are retained as metadata but are not yet executed by the prototype. The HAWK CHUA platform branch still needs the matching source/header and build integration before this can be called the active FM1 event path. End-to-end validation across live MIDI, ARP, SEQ and generated/user-authored parts remains open.