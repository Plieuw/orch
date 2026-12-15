# ORCH event scheduler

The scheduler is the common bounded event boundary for live MIDI, Tonnetz and
ARP output. It does not generate harmony or alter source events.

## Contract

- Fixed capacity: 64 queued events; no heap allocation.
- Batch enqueue is atomic. If the batch plus any required generated NOTE_OFF
  events does not fit, the entire batch is rejected and counted.
- A NOTE_ON with non-zero `duration_frames` receives a matching NOTE_OFF
  unless the same batch already supplies one for that note ID.
- Explicit ARP NOTE_ON/NOTE_OFF pairs remain explicit and are not duplicated.
- Events are ordered by target frame; at the same frame NOTE_OFF precedes
  NOTE_ON. Equal-type events retain insertion order.
- Dispatch has a caller-supplied maximum event count. It must be called at a
  bounded control/audio-block boundary, never from a per-sample loop.
- The dispatcher uses the engine's configured family for the event's part.
  NOTE_OFF is keyed only by note ID.

## Limits and next integration work

This first scheduler deliberately has no tempo map and does not translate
duration_ticks. Producers must supply valid target_frame values. Callers must
not enqueue batches whose target frames are more than half the uint32 frame
range into the future (wrap-safe comparison). Queue overflow rejects whole
batches; the upstream producer should retry or reduce event density rather
than partially inserting notes. Live MIDI note-ons without duration still
require an explicit matching note-off from the MIDI event source.

The scheduler is a host-tested core module, not yet wired into the FM1 runtime.
The current dispatch operation is bounded by `max_events`, but queue removal
is O(capacity); capacity is intentionally small and should be profiled on the
target before increasing it.
