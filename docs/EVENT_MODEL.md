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
The queue is a bounded fixed-storage min-heap (128 entries). Producers may submit events in any order; the heap orders them by absolute `target_frame`, preserving submission order for equal-frame events. Frame comparisons are wrap-safe when no event is more than 2^31-1 frames into the future. Push and pop are bounded O(log N), with no heap allocation.

Tonnetz emits note intents with duration metadata; ARP expands each intent into a bounded, sorted note-on/off event list. The integrated sequence scheduler merges the four lane streams and submits them to the shared heap. Live MIDI events may arrive after future note-offs have already been scheduled; the heap reorders them by sample deadline rather than rejecting them as late submissions. All producer calls are serialized on the FM1 audio core. This is not a cross-core synchronization contract; do not move event production to the optional second core without adding and testing a target-specific synchronization mechanism.

## Overflow policy
Optional note-ons and noncritical events are rejected when the heap is full and increment the overflow counter. A note-off or all-off request that cannot enter raises a pending all-off latch; the consumer emits this fail-safe event at its next poll and clears queued events. It may release more voices than requested, but prevents saturation from leaving notes held indefinitely. Normal note-offs retain their target frame and ownership token.

The pending latch is not a substitute for normal queue capacity. Profile dense ARP/SEQ and live MIDI workloads; if overflow is frequent, increase capacity or improve ingress scheduling rather than weakening note lifecycle guarantees.

## Real-time contract
- No heap allocation, blocking mutex, file I/O or logging in the audio callback.
- Queue storage is statically allocated by its owner.
- Audio-side pop and producer insertion are bounded O(log N) operations over 128 fixed entries.
- Tempo conversion, stream merging, phrase analysis and event generation happen outside the callback.
- The conductor may add bounded performance metadata and timing intent, but may not create, delete, transpose or reharmonize principal notes.
- Player and articulation layers preserve source identity and note-off ownership.

## Integration boundary

The canonical event record and queue now drive the standalone ORCH prototype renderer. Portable Tonnetz and ARP articulation modules now generate note intents and performance event lists. The sequence scheduler merges four lane streams into the timestamp-ordered event heap; live MIDI can be inserted ahead of already queued future note-offs. Note-on and note-off events are applied at their absolute target frame during rendering, and legacy note APIs are adapters that create canonical events. Control and articulation events are retained as metadata but are not yet executed by the prototype. The HAWK CHUA ORCH branch now includes the canonical heap, Tonnetz, ARP articulation and sequence scheduler, and routes the SEQ control/clock path into Tonnetz generation. The latest JieLi firmware build and end-to-end validation across live MIDI, Tonnetz/ARP and external/user-authored events remain open.