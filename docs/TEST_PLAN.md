# ORCH validation plan

Tests are separated into portable host tests, firmware-build checks and physical FM1 measurements. Passing one layer does not imply the others passed.

## M0 — platform baseline
- Record exact FM1 board/chip revision, firmware commit, toolchain and build configuration.
- Confirm callback ownership, sample rate, render block, DMA half-buffer and memory map from the selected build.
- Measure idle load and a minimal render callback; retain linker map and stack high-water marks.

## M1 — canonical event model
Host tests cover stable same-frame order, due/future events, frame wrap, source-event and note ownership metadata, rejection of out-of-order submissions, queue saturation and note-off escalation to all-off. Verify no heap allocation and no unbounded queue traversal.
Queue tests must exercise the fixed-capacity timestamp min-heap on the target compiler, including out-of-order insertion, stable equal-frame ordering, frame wrap and all-off escalation. All producer calls remain serialized on the audio core; this is not a cross-core lock-free contract.

## M2 — conductor
- With expressive controls neutral, event frames and note identities match input exactly.
- Timing correction is bounded and cannot reorder adjacent events.
- Dynamics and phrase cues change expression only; never pitch or note identity.
- Output is deterministic for a fixed event stream and seed.

## M3 — player state
- Multiple player states remain independent while sharing read-only tables.
- Player differences are bounded and correlated within a section.
- Precision mode disables humanization without changing source events.

## M4 — articulation
- Principal notes and durations remain traceable.
- Ornaments are opt-in, range-safe, budget-limited and deterministic for a fixed seed.
- Dense passages cannot break note-off pairing.

## M5 — Tonnetz composition + ARP articulation
- User-selected P/L/R/HOLD Tonnetz paths generate deterministic harmonic progressions.
- Four voice lanes remain in register, avoid crossing and minimize movement.
- Every Tonnetz note intent carries source identity, part/lane, velocity and duration.
- ARP converts note intents into opt-in legato/détaché/staccato/spiccato/trill/turn/grace/tremolo event lists.
- Ornament subevents preserve parent-event traceability and are capability-filtered by instrument family.
- Tonnetz distance, harmonic tension and voice movement are exposed as matrix source metrics.
- Live MIDI and external sequence ingress are merged by one serialized scheduler; the audio callback receives only ordered events.

## M6/M7 — sound and hardware
- Compare dry signal, section balance, articulation and shared reverb by listening tests.
- Measure worst-case render time with dense chords, transitions, all active sections and long reverb tails.
- Record CPU load, DMA late/underrun counters, `.data`, `.bss`, `.pool`, stack and flash use.
- Repeat with optional second-core configuration enabled and disabled where supported.
- Test overload behavior and verify optional detail degrades before event correctness or audio deadlines.

No maximum polyphony, final CPU percentage or acoustic realism claim is accepted without reproducible target measurements.
