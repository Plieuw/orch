# ORCH — project status and implementation contract

**Project:** FM1 Virtual Orchestra  
**Repository:** [Plieuw/orch](https://github.com/Plieuw/orch)  
**Working branch:** `feature/orch-engine-prototype`  
**Status date:** 2026-12-15

This document is the current project-level source of truth. It separates implemented portable code, firmware integration, design-only subsystems and hardware validation. A passing host test is not a hardware validation result.

## 1. Product definition

ORCH is a CPU-conscious, human-directed virtual orchestra for the M-VAVE FM1. The musician remains the composer and musical director. ORCH supplies coordinated virtual players, instrument-family behavior, phrasing, dynamics, articulation and ensemble cohesion.

The conductor is **performance intelligence only**. It may coordinate timing, expression, dynamics, phrasing and section balance within bounded limits. It must never compose, delete, transpose, reharmonize or silently rewrite source notes, the user's Tonnetz path or the principal pitches.

### Non-negotiable musical contracts

1. Preserve source-note identity, pitch, ownership and intended duration.
2. Keep composition, orchestration, performance interpretation and synthesis as separate layers.
3. No hidden random chord progression or automatic harmonic substitution.
4. Humanization is optional and bounded; neutral mode follows the source exactly.
5. Every note-on has a uniquely owned note-off, including overlapping same-pitch notes.
6. Existing ARP/KARMA/SEQ timing behavior remains a compatibility contract in the firmware integration path.
7. CPU overload sheds optional detail before event correctness, note-offs, pitch or audio deadlines.

## 2. Current repository reality

The ORCH repository contains a portable C prototype and host tests. It is not, by itself, a complete flashable FM1 firmware tree.

### Implemented in this repository

| Area | Current implementation | Boundary |
|---|---|---|
| Audio prototype | Fixed-storage renderer; 8 voice slots; shared phase/sine-table renderer; up to four additive partials; optional deterministic transient noise | Timbral sketches, not finished acoustic models |\n| Performance controls | Fixed per-part state for CC2 excitation, CC11 expression and section gain; neutral defaults preserve prior balance; CC2 shapes harmonic/transient excitation while CC11 scales post-envelope level | No conductor timing compensation, phrase curves, vibrato or autonomous humanization yet |
| Instrument profiles | 38 data-driven profiles across strings, winds, brass, plucked/keyboard and percussion | Approximate registers and simplified spectra; not samples or full physical models |
| Event queue | Fixed-capacity 128-entry timestamp min-heap; absolute target frames; stable same-frame order; wrap-safe frame comparison | Producers are serialized; not a cross-core lock-free queue |
| Event ownership | Source/event/note/parent IDs and explicit duration metadata; legacy note adapters | End-to-end firmware ingress still needs validation |
| Overflow safety | Optional attacks can be rejected; unqueueable note-off escalates to all-off safety latch | Stress behavior must also be checked in target firmware |
| Tonnetz | Deterministic P/L/R/HOLD transforms; four register lanes; bounded voice-leading; step velocity/gate and musical metrics | UI/path editor and full live firmware workflow remain open |
| ARP articulation | Context-aware, bounded planner for opt-in articulation/ornament events; parent-event traceability and family capability filtering | It is not an independent arpeggiator; acoustic execution is still limited by the sound engine |
| Sequence integration | Portable Tonnetz/ARP lane merge and host tests | Complete live MIDI + external sequence ingress integration remains open |
| Tests | Strict C99 host tests for engine, event queue, Tonnetz, ARP, sequence integration; sanitizer job | Host tests do not measure FM1 CPU, RAM or audio quality |

The current portable engine's `ORCH_MAX_VOICES` is **8**. This is a compile-time prototype capacity, not a measured FM1 polyphony result. The separate HAWK CHUA integration branch has been developed with a 16-slot configuration; keep that as a distinct integration/build fact and do not silently transfer its numbers to this repository's portable engine.

### Designed but not yet implemented as complete ORCH subsystems

- Full conductor state machine and section-cohesion controller.
- Complete player performance models (bow/breath/embouchure, vibrato and transitions).
- Production-grade instrument-family excitation and resonators.
- Shared stereo orchestral reverb implementation in the ORCH repository.
- Final ORCH UI, modulation-matrix wiring and preset/scene persistence.
- Complete divisi controls and measured section/part allocation policy.
- End-to-end MIDI/USB/BLE/clock integration in a single release firmware.

## 3. Musical architecture

```text
User / MIDI / external sequence
             |
       Source note layer
             |
   Tonnetz (optional composition source)
             |
     Orchestration / divisi
             |
    Conductor + player models
             |
      ARP articulation layer
             |
  Canonical event scheduler / ownership
             |
       Shared voice allocator
             |
  Instrument-family synthesis / sections
             |
   Dry master + shared stereo reverb
             |
          FM1 output
```

All sources converge on one event and voice lifecycle. A layer may add performance metadata or traceable subevents, but it may not conceal a rewrite of the source composition.

### Tonnetz, ARP and SEQ

- **Tonnetz** is the user-directed harmonic-path sequencer. The user chooses transformations and path; P/L/R/HOLD steps are deterministic. Four lanes represent bass, tenor, alto and soprano with bounded registers and voice-leading.
- Held notes seed the Tonnetz root; the selected major/minor third establishes initial triad quality. Tonnetz follows the existing internal or incoming MIDI clock.
- **ARP in ORCH mode** is downstream articulation/ornament interpretation, not a second independent arpeggiator or note-order generator. It is opt-in; default ornament probability and density are zero.
- **SEQ / existing ARP / KARMA** must retain their existing timing, clock, swing, gate, accent, probability and note ownership behavior in the compatibility path. ORCH must not change those behaviors by accident.
- The modulation matrix may route Tonnetz distance, harmonic tension, voice movement, ARP/SEQ velocity, accent, probability and articulation to performance destinations. These routes shape expression/excitation only; they cannot change the chosen Tonnetz path or principal note pitches.

## 4. FM1 platform and resource constraints

The inspected FM1 reference firmware is JieLi AC79, stereo I2S output, double-buffered DMA, nominal 44.1 kHz, 128-frame DMA half-buffers and 32-frame render/control blocks. The reference project declares 72 KiB for small `.data/.bss` RAM and a 360 KiB large pool. These are source/configuration facts from the inspected firmware tree, not universal guarantees for every board/build.

- 128 frames at 44.1 kHz is approximately 2.90 ms per DMA half-buffer.
- 32 frames at 44.1 kHz is approximately 0.73 ms per render/control block.
- The reference synth's four voices are a project setting, not a silicon maximum.
- The second AC79 core is optional/guarded; do not assume cross-core event production without a tested synchronization design.

### Protected shared reverb reservation

Reserve **64 KiB in the large pool** for one shared stereo orchestral reverb subsystem. This is a planning ceiling, not memory already allocated by the ORCH prototype. It is not per player and must not be consumed by additional voices or unrelated effects.

The current preferred design donor is the Mutable Instruments Clouds Griesinger/Dattorro topology, adapted into ORCH-owned fixed buffers. The existing HAWK CHUA FDN is the FM1-native A/B reference. Do not instantiate both complete reverbs at once. Final topology, pre-delay and CPU cost remain subject to linker-map and target profiling.

## 5. Firmware integration boundary

The ORCH repository is the central home for product definition, portable engine, architecture, tests and resource decisions. The current FM1 platform/flashable integration work is maintained separately in [Plieuw/hawk-chua, branch orch/first-engine](https://github.com/Plieuw/hawk-chua/tree/orch/first-engine), with [integration PR #8](https://github.com/Plieuw/hawk-chua/pull/8).

That split is deliberate for now:
- ORCH owns the engine contract and portable tests.
- HAWK CHUA/Felucca owns boot, board support, codec, DMA, installer and the currently integrated firmware build.
- Changes that prove stable in the firmware integration should be brought back into ORCH as portable code, tests or documented interface changes.
- A HAWK CHUA artifact must not be described as a standalone ORCH firmware release.

## 6. Build and validation status

The ORCH host workflows on the current branch have passed for the latest documented commit at the time of this revision:
- [ORCH host tests — run 49601908221](https://github.com/Plieuw/orch/actions/runs/49601908221)
- [ORCH event model — run 49601908219](https://github.com/Plieuw/orch/actions/runs/49601908219)

These runs validate the portable C test suite only. They do **not** establish:
- a successful ORCH-specific FM1 firmware build;
- physical FM1 playback or stability;
- actual CPU percentage, worst-case cycles or DMA deadline margin;
- final RAM/pool usage or reverb fit;
- a measured maximum polyphony;
- finished acoustic realism across all 38 profiles.

No release-ready or hardware-validated claim is made.

## 7. Priority roadmap

### P0 — Make the portable contract authoritative
- Keep the event model, note ownership and source-preservation rules stable.
- Align README, architecture, UI contract and tests with actual code.
- Ensure all host workflows run on every project change.

### P1 — Complete the shared event and performance path
- Integrate live MIDI, Tonnetz, external sequence and legacy ARP/SEQ through one serialized ingress contract.
- Verify note-off ownership, overlapping notes, tempo changes, queue overflow and all-off recovery.
- Add the minimal deterministic conductor; neutral settings must reproduce source timing/pitch exactly.

### P2 — Player and instrument behavior
- Implement compact per-player expression and articulation state.
- Keep CC11 expression and CC2 breath/excitation independent.
- Profile-aware envelopes: sustained instruments use A-H-D-S-R; plucked/struck instruments use one-shot A-D with note-off damping.
- Keep per-part instrument selection and bounded section/divisi allocation explicit.

### P3 — Shared orchestra space
- Implement one shared stereo reverb with section sends and protected dry path.
- Verify impulse response, stereo decorrelation, mono fold-down, tail behavior and parameter smoothing.
- Keep total reverb memory within the 64 KiB reservation unless the project budget is deliberately revised.

### P4 — FM1 UI and scene workflow
- Simple existing-control-based interface: HOME, PART, ENVELOPE, PERFORMANCE, TONNETZ and SPACE.
- Expose ARP/SEQ performance sources and destinations in HOME → LOGIC → PERFORMANCE → modulation matrix.
- PRESETS scenes should eventually store orchestra, envelopes, FX, ARP and SEQ state together.
- Do not add a separate nested menu system.

### P5 — Target measurements and release gate
- Build on the exact supported FM1 revision and record commit/toolchain/configuration.
- Measure worst-case render time, DMA late/underrun counters, CPU, stack, `.data/.bss/.pool`, flash and voice steals.
- Test 1/2/4/8/12/16 requested voices as stress points; report only the highest stable measured configuration.
- Run dense chords, fast staccato, long releases, all sections, clock changes, long reverb tails and parameter movement.
- Perform listening A/B tests and document known limitations before any stable release.

## 8. Definition of done

A feature is complete only when its code, tests, docs and status agree. For firmware-facing features it must also build in the selected FM1 environment. For real-time claims it must be measured on physical hardware. Compilation, host tests and a successful firmware build are separate validation levels.

**Guiding rule:** the musician writes and directs the music; ORCH makes the ensemble perform it.
