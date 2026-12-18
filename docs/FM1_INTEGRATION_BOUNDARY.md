# FM1 integration boundary

Status: portable ORCH control/transport foundation is implemented on
`fm1-integration` (2026-12-17). The repository owns the canonical orchestral
engine, musical logic, transport composition, UI model/renderer and host tests.
This does **not** claim a complete JieLi AC79 target build or physical FM1
validation.

## 1. Source of truth

**`Plieuw/orch` is the canonical ORCH project.** The `fm1-integration`
branch owns the portable orchestra engine, event model, Tonnetz, separate
chord-ARP and articulation layers, instrument presets, performance/player
allocation, scheduler, sequence/ARP transport, shared room, eight-page UI
model/renderer, tests and resource contracts.

**`Plieuw/hawk-chua` remains the FM1 platform/integration repository.** It
owns the JieLi AC79 target, boot/runtime, audio DMA, LCD primitives, physical
button/encoder scanning, storage/OTA and target MIDI/BLE plumbing. Its role is
to host a thin, version-pinned adapter to ORCH, not a second independently
evolving orchestra engine.

Do not develop core musical behavior only in HAWK CHUA and later assume it
exists in ORCH. Continue to make portable behavior and tests here first.

## 2. Canonical portable modules

The current branch contains:

- `orch_event.h`: canonical timestamped NOTE_ON/NOTE_OFF event payloads and
  source/parent identity.
- `orch_tonnetz.h/.c`: four-lane P/L/R/HOLD harmonic path and constrained
  orchestral voicing.
- `orch_arp_pattern.h/.c`: separate chord traversal, subdivision, octave
  span and gate.
- `orch_arp.h/.c`: separate family-aware articulation/ornament transformer.
- `orch_scheduler.h/.c`: fixed 64-event timestamp scheduler and bounded
  performance-aware dispatch.
- `orch_transport.h/.c`: portable composition of Tonnetz SEQ, chord ARP,
  parallel channel-10 percussion and the scheduler, with independent run states
  and bounded rollback on rejected event batches.
- `orch_percussion.h/.c`: five fixed 16-step percussion pattern families and
  bounded 1x/2x/4x drum subdivisions with paired note lifecycle events.
- `orch_engine.h/.c`, `orch_performance.h/.c` and preset modules: portable
  16-voice engine prototype, virtual player/section ownership and instrument
  profiles.
- `orch_reverb.h/.c` and `orch_space_control.h/.c`: one shared stereo
  orchestral room and section sends.
- `orch_ui.h/.c`: canonical eight-page snapshot/navigation model and fixed
  240×124 renderer using only rectangle, line and text callbacks.
- Strict C99 host tests for engine, performance, scheduler, Tonnetz, ARP,
  presets, reverb, SPACE, combined transport and UI behavior.

The native renderer is portable; target LCD drawing primitives and physical
input scan codes remain platform responsibilities.

## 3. Ownership map

| Concern | Canonical owner | FM1 integration responsibility |
|---|---|---|
| Event IDs, note lifecycle and payload | ORCH event module | Translate incoming MIDI/firmware input into canonical events |
| Tonnetz path and four source lanes | ORCH Tonnetz | Supply the shared musical clock and step timing |
| Chord arpeggiation | ORCH ARP-pattern module | Expose ARP controls and submit current held MIDI chords when needed |
| Articulation/ornaments | ORCH articulation module | Expose family-valid settings; preserve opt-in defaults |
| SEQ + ARP composition | ORCH transport | Call sequence-step from the clock; dispatch through the scheduler |
| Event ordering and divisi ownership | ORCH scheduler/performance | Invoke bounded dispatch at the platform audio-block boundary |
| Instrument presets/ranges | ORCH preset module | Display names and apply selected preset through public APIs |
| Voice allocation and synthesis prototype | ORCH engine | Integrate audio callback/DMA and profile target CPU/RAM |
| Shared reverb | ORCH reverb | Bind one room to the target audio graph and validate resources |
| Seven-page information architecture | ORCH UI model/specification | Bind renderer callbacks to native FM1 LCD primitives |
| Buttons, encoders, LEDs, display, storage, OTA | HAWK CHUA | Map physical controls; keep ORCH guarded and preserve legacy behavior |
| MIDI and BLE transports | HAWK CHUA | Preserve existing input/output and feed ORCH without replacing transport |
| Scene schema and musical defaults | ORCH | Use HAWK storage only as persistence backend |

## 4. Musical and integration invariants

1. SEQ owns the Tonnetz harmonic path, four lane voicing, step transform,
   velocity and gate.
2. ARP owns traversal of the active chord: pattern, direction, subdivision,
   octave span and gate. It does not rewrite Tonnetz harmony.
3. SEQ and ARP have independent run states and separate UI pages. They may run
   independently or together on the same musical clock.
4. Articulation/ornaments are a third layer. Do not conflate them with chord
   ARP; ornament probability/density remains zero unless explicitly enabled.
5. Channel-10 percussion remains a MIDI/percussion concern on the shared
   clock. It must not be transposed or consumed as melodic chord material.
6. UI actions call the canonical transport setters. In particular, starting
   ARP uses its setter so traversal state is reset only on a stopped-to-running
   transition.
7. UI and platform controls run in the main/control loop. No UI drawing,
   allocation, logging, parameter parsing or transport generation belongs in
   the sample render loop.
8. Do not expose a 128-parameter surface. Instrument choice is preset-first;
   only musically meaningful controls appear on the eight pages.
9. Keep the shared stereo reverb as one orchestra-level resource with section
   sends. Do not instantiate one reverb per player.
10. Hardware-specific code stays behind the ORCH compile guard. With ORCH
    disabled, legacy HAWK CHUA UI and preset semantics must remain unchanged.
11. A successful host test is not a target build or hardware test. Report each
    separately.

## 5. Portable implementation status

- [x] Canonical eight-page UI model and fixed 240×124 renderer.
- [x] Independent SEQ and ARP UI state/actions bound to canonical transport.
- [x] Portable Tonnetz-to-ARP transport composition.
- [x] SEQ-only, ARP-only, combined SEQ+ARP and scheduler-rejection tests.
- [x] Host CI includes strict C99 builds and sanitizers for the transport/UI
  changes.
- [ ] Bind the native renderer callbacks to the real FM1 LCD primitives.
- [ ] Map real PLAY, page, SELECT and encoder scan codes to the portable UI.
- [ ] Connect the FM1 clock callback to `orch_transport_sequence_step()`.
- [ ] Route due events through `orch_scheduler_dispatch_performance()` at the
  correct platform boundary.
- [ ] Validate external MIDI and BLE input/output, including held-chord ARP,
  note-off identity and clock behavior.
- [ ] Verify the ORCH-enabled and legacy HAWK CHUA builds.
- [ ] Measure target RAM, CPU, audio deadline, DMA behavior and actual voice
  capacity; then listen-test on physical FM1 hardware.

## 6. Next integration sequence

1. Pin the exact `fm1-integration` commit in the HAWK CHUA integration branch
   and import the portable headers/sources reproducibly.
2. Add a thin platform adapter for LCD callbacks, physical button scan codes
   and encoder detents. Keep all drawing and control work outside the audio
   sample callback.
3. Route PLAY/SEQ and ARP controls through the new independent UI setters.
   Preserve the separate pages and shared clock.
4. Feed MIDI input into the canonical event path; when SEQ is stopped and ARP
   is running, provide the current held chord to the transport. Keep BLE MIDI
   and existing MIDI output paths intact.
5. Dispatch due events through the canonical scheduler/performance allocator,
   preserving event IDs, note-offs, percussion decay and divisi ownership.
6. Build both ORCH-enabled and legacy firmware. Only after a successful target
   build, profile CPU/RAM/DMA and validate timing, LCD bounds, MIDI/BLE and
   physical audio behavior.

Related documents: [Architecture](ARCHITECTURE.md),
[Branch consolidation](BRANCH_CONSOLIDATION.md),
[ORCH UI implementation plan](ORCH_UI_IMPLEMENTATION_PLAN.md),
[Canonical UI port](ORCH_UI_CANONICAL_PORT.md),
[UI visual specification](ORCH_UI_VISUAL_SPEC.md),
[Sequence transport](SEQUENCE_TRANSPORT.md),
[Tonnetz, sequence and ARP semantics](TONNETZ_SEQUENCE_ARP.md),
[DSP budget](DSP_BUDGET.md) and [shared reverb design](REVERB_DESIGN.md).

FM1 platform prototype reference:
[HAWK CHUA ORCH UI contract](https://github.com/Plieuw/hawk-chua/blob/orch/first-engine/docs/ORCH_UI_SIMPLE.md).


## 7. Portable semantic input dispatch

ORCH now exposes `orch_ui_handle_control()` in
`firmware/include/orch_ui_input.h`. A platform adapter translates its own
physical scan codes into semantic events; the ORCH layer does not assume FM1
button numbers, encoder wiring, debounce behavior or key-matrix layout.

Supported events include page previous/next, independent SEQ and ARP toggles,
SEQ-step previous/next, percussion-step previous/next, three percussion hit
slot toggles, SPACE focus, and encoder detents. Step navigation is accepted
only on its corresponding page. Page navigation wraps across the eight native
pages. The dispatcher is control-rate only and does not touch MIDI/BLE,
clock generation, audio callbacks or dynamic allocation.

The target adapter must still supply the real FM1 scan-code mapping and
display callbacks. Those hardware facts are intentionally not guessed here.


## 8. Display snapshot and logical keyboard-LED feedback

The UI snapshot remains the single read model for the native LCD renderer and
now also feeds `orch_ui_build_led_frame()`. The function produces sixteen
logical 7-bit intensity values (0..127), with no hardware scan-code or wiring
assumptions. The FM1 adapter maps these logical slots to whichever key LEDs
are available; it must not change the audio/MIDI path.

Page feedback is intentionally semantic:
- HOME marks the selected orchestral seat and shows compact voice/steal levels.
- PART marks the playable-register span and its boundaries.
- ENVELOPE and PERFORMANCE expose their four principal values as intensities.
- SEQ lights configured steps and sets the selected step to exactly 127.
- ARP exposes mode, octave span, rate, gate and independent SEQ/ARP run states.
- SPACE shows either shared-room parameters or the four section sends.
- PERCUSSION marks active pattern steps and sets the selected step to exactly
  127, matching the SEQ focus convention.

All intensities are bounded to 0..127. The logical frame is a fixed-size
stack/static-friendly buffer and performs no allocation. LCD drawing and LED
writes remain main/control-loop operations, never audio-callback work.


## 9. Single-snapshot presentation entry point

`orch_ui_present()` is the portable main-loop entry point for the output
adapter. It reads the UI snapshot once, renders the 240×124 LCD through the
existing bounded primitive callbacks, builds the 16-value logical LED frame,
and passes that frame to one platform LED-write callback. The LCD and LEDs
therefore describe the same UI state for each presentation pass.

The output callback is deliberately a thin hardware boundary: it maps the
logical LED indices to physical LEDs and applies the platform's brightness
semantics. The ORCH presentation function performs no allocation and must be
called from the main/control loop, not an audio or interrupt callback.


## 10. Explicit orchestral-part selection controls

The semantic input dispatcher also supports previous/next part selection.
The control wraps over the compile-time `ORCH_MAX_PARTS` range and changes
only `ui->selected_part`; it does not alter the part's MIDI channel,
instrument preset, section routing, note state or transport. This gives a
physical FM1 adapter a clean way to map dedicated navigation keys without
depending on encoder assignment. Existing encoder-based part selection stays
available as an alternate interaction.


## 11. Eight-part LED seat mapping and page-count reconciliation

The HOME logical LED frame now assigns one distinct position to each of the
eight `ORCH_MAX_PARTS`. Pool activity and voice-steal diagnostics occupy
separate positions, so selecting parts 0–7 cannot alias another part's LED.
A regression assertion covers selection of part 6 and the diagnostic scaling.

The canonical UI contract is eight musical pages: HOME, PART, ENVELOPE,
PERFORMANCE, TONNETZ/SEQ, ARP, SPACE and PERCUSSION. Older seven-page wording
in planning material was stale after the percussion page was added. The visual
specification and implementation plan now reflect the implemented page set.
