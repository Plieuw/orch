# ORCH validation plan

Validation is split into four independent levels. Passing one level never implies that the next level passed.

1. **Portable host tests** — deterministic C behavior, bounds, event ownership and sanitizers.
2. **Firmware build** — compile/link against the selected FM1 firmware/toolchain.
3. **Target instrumentation** — CPU, DMA, RAM/pool, stack and overload behavior on physical FM1 hardware.
4. **Musical validation** — listening A/B tests and playability across instruments, sections and dynamics.

## Current evidence

The current ORCH branch has successful host workflow runs:
- [ORCH host tests, run 49601908221](https://github.com/Plieuw/orch/actions/runs/49601908221)
- [ORCH event model, run 49601908219](https://github.com/Plieuw/orch/actions/runs/49601908219)

Coverage includes:
- per-part CC2 excitation, CC11 expression and section-gain controls, including neutral defaults and parameter bounds;
- strict C99 compilation with `-Wall -Wextra -Werror -pedantic`;
- engine rendering, note-on/off, overlapping same-pitch ownership and release tails;
- fixed-capacity event queue, absolute-frame dispatch and overflow/all-off safety behavior;
- instrument-profile selection, representative register checks and nonzero output;
- Tonnetz transform and four-lane tests;
- ARP articulation planner tests;\n- per-part performance-control tests for CC2/CC11 independence, neutral defaults, section gain and bounds;
- integrated Tonnetz/ARP sequence tests;
- AddressSanitizer and UndefinedBehaviorSanitizer run for the engine test.

The portable renderer currently has **8 voice slots**. Host tests prove the allocator behavior at that configured capacity; they do not prove an FM1 can render eight voices within its audio deadline. The 38 profiles are simplified timbral sketches, not finished acoustic instruments.

## H0 — portable host validation

For every change to engine, event, Tonnetz, ARP or sequence code:
- strict C99 build with warnings as errors;
- unit tests for changed modules;
- integration tests for shared event and note ownership;
- ASan/UBSan on memory-sensitive code;
- deterministic replay with fixed inputs;
- queue saturation and note-off recovery;
- verify no heap allocation or unbounded traversal in render path.

Add tests whenever a bug is fixed. Keep test names and documentation aligned with the actual test files.

## H1 — canonical event model

- Stable ordering for events targeting the same frame.
- Out-of-order producer submissions sorted by absolute frame.
- Wrap-safe frame comparisons within the documented horizon.
- Correct source-event, parent-event and note ownership metadata.
- Overlapping same-pitch note-ons release independently.
- Note-off under queue saturation triggers the documented all-off safety latch.
- No note remains held after panic/all-off.
- No cross-core assumptions: producer calls remain serialized until a target-specific synchronization mechanism is designed and tested.

## H2 — Tonnetz / ARP / SEQ

- P/L/R/HOLD transformations are deterministic and follow the user's selected path.
- Held-note root seeding and initial triad quality are deterministic.
- Four lanes remain within their selected registers and avoid voice crossing.
- Lane velocity and gate are preserved.
- ARP default probability/density is zero.
- ARP ornaments are opt-in, bounded, instrument-capability filtered and linked to parent events.
- ARP never becomes a second independent note-order or harmonic progression generator.
- Sequence scheduler merges lane streams without losing note ownership or target-frame ordering.
- Existing legacy ARP/KARMA/SEQ clock, swing, gate, accent, probability and output behavior remains unchanged in compatibility mode.

## H3 — conductor and player behavior

- With conductor controls neutral, source pitch, event identity and timing are unchanged.
- Timing compensation is bounded and cannot reorder events.
- Dynamics and expression affect performance controls only.\n- CC2 scales harmonic/transient excitation while CC11 scales post-envelope mix level; each leaves the other unchanged.\n- Neutral performance state reproduces the previous expression/excitation/section gain defaults.
- No conductor output may create/delete/transpose/reharmonize principal notes.
- Player states are independent where required and share only read-only tables/common controls.
- Precision mode disables humanization without changing source events.
- Section variation is correlated and bounded, not independent random noise.
- CC11 expression and CC2 excitation/breath remain independent.

## H4 — firmware integration

- Record exact FM1 board/chip revision, firmware commit, toolchain and build configuration.
- Confirm platform adapter ownership of codec, DMA, callback and MIDI/clock ingress.
- Confirm render callback does not allocate, block, log synchronously or perform file I/O.
- Verify all event producers are serialized or protected by an explicitly tested synchronization design.
- Build the exact selected firmware branch and archive the linker map and artifact metadata.
- Confirm legacy mode remains unchanged when ORCH mode is disabled.

A HAWK CHUA integration build is evidence for that integration branch only; it is not automatically a standalone ORCH firmware release.

## H5 — physical FM1 real-time and memory validation

Record:
- average and worst-case audio ISR/render time;
- DMA late/underrun counters;
- CPU load at 1, 2, 4, 8, 12 and 16 requested voices;
- balanced four-part load and single-part stress load;
- all sections active with dense note transitions;
- short and long shared reverb tails;
- CPU cost while moving envelope, articulation and reverb parameters;
- linker map: `.data`, `.bss`, `.pool`, stack and flash;
- stack high-water marks for every used core;
- queue high-water mark, event overflow and voice-steal counts.

Repeat with optional second-core operation enabled and disabled where supported. Do not generalize one board/configuration result to every FM1 revision.

### Protected resource constraints

- The shared stereo reverb has a **64 KiB planning reservation** in the large pool. Verify the actual linked footprint.
- The inspected reference has 128-frame DMA half-buffers at nominal 44.1 kHz (about 2.90 ms) and 32-frame control/render blocks (about 0.73 ms).
- Leave explicit CPU and memory headroom; do not allocate the entire pool to voices.
- Report the highest stable measured voice count, not the requested or compile-time count.

## H6 — musical and acoustic validation

For each instrument family:
- sustained notes and short attacks;
- low, middle and high register;
- soft and strong velocity;
- repeated notes and overlapping releases;
- legato and detached phrases;
- dense chords and exposed solo lines;
- mono compatibility and stereo placement;
- section balance with the shared reverb;
- A/B against a neutral reference and against the source sequence.

For reverb:
- impulse response and energy-decay curve;
- stereo correlation and mono fold-down;
- fast staccato and dense sustained passages;
- separate section sends;
- parameter movement during a long tail;
- normal bypass tail preservation and explicit hard bypass.

## Release gate

Do not call a build hardware-ready until:
- host and integration tests pass;
- exact firmware build succeeds;
- physical FM1 tests meet the DMA deadline without underruns;
- linker map confirms memory limits and the protected 64 KiB reverb reserve;
- stable polyphony is measured and documented;
- listening tests demonstrate acceptable instrument/section behavior;
- known limitations and recovery procedure are documented.
