# ORCH Architecture

> Current implementation and validation facts live in [PROJECT_STATUS.md](PROJECT_STATUS.md). This document defines the intended architecture; it must not be read as a claim that every subsystem is implemented.

## 1. Product contract

ORCH is a CPU-conscious, human-directed virtual orchestra for the M-VAVE FM1. The musician is the composer and director. ORCH supplies virtual players that interpret the user's notes and musical intent through coordinated phrasing, dynamics, articulation, register-aware orchestration and ensemble cohesion.

The conductor is **not a composer**. It may coordinate bounded timing, expression, dynamics and section behavior. It must never generate, delete, transpose, reharmonize or silently rewrite the user's source notes, Tonnetz path or principal pitches.

### Non-goals

- Autonomous composition or hidden/random chord progressions.
- Random timing/pitch offsets as a shortcut for realism.
- A full independent synthesizer/effects chain for every player.
- Full acoustic physical simulation for every instrument on the FM1.
- Desktop sample libraries or large machine-learning models as runtime dependencies.

## 2. Layered architecture

```text
User keys / MIDI / external sequence
                 |
          Source note layer
                 |
       Tonnetz (optional source)
                 |
       Orchestration / divisi
                 |
      Conductor + player models
                 |
        ARP articulation layer
                 |
   Canonical event scheduler/ownership
                 |
        Shared voice allocator
                 |
   Instrument-family synthesis/buses
                 |
       Dry master + shared stereo reverb
                 |
              FM1 output
```

The layers exchange explicit events and bounded performance parameters. No layer may silently change the musical meaning of an upstream layer.

## 3. Composition and source ownership

Inputs may include live keys, MIDI, user-authored sequences, Tonnetz and external sequencers.

Every source note retains:
- source and event identity;
- note ownership identity;
- pitch, velocity and intended duration;
- channel/part/lane and musical position when available.

Harmony is context, not permission to rewrite notes. Source identity and duration remain traceable through orchestration and articulation. Overlapping same-pitch notes must have distinct ownership tokens and independently correct note-offs.

### Tonnetz

Tonnetz is the user's harmonic-path composition sequencer. It provides deterministic P/L/R/HOLD transformations, four bounded bass/tenor/alto/soprano lanes, per-step velocity/gate and voice-leading within selected registers. Held notes seed the root; the selected major/minor third determines initial triad quality. The user owns the path; there is no hidden random progression.

Tonnetz emits note intents, not audio. Each intent includes source identity, lane/part, target frame or musical tick, velocity and duration intent.

## 4. Orchestration and divisi

Orchestration maps note intents to instrument parts, sections and virtual players.

Responsibilities:
- instrument playable/preferred range;
- explicit part/section assignment;
- lane-to-part mapping and divisi policy;
- continuity and voice-leading metadata;
- predictable allocation and overload reporting.

The four Tonnetz lanes provide the initial bass/tenor/alto/soprano division. This is not yet a complete user-configurable section-divisi system. The implementation must not silently discard notes when requested parts exceed resources; overload behavior must be explicit, observable and deterministic.

## 5. Conductor and player models

### Conductor

The conductor is a compact deterministic performance coordinator, not an AI model and not a composition engine.

Inputs:
- user tempo or incoming MIDI clock;
- explicit phrase/bar/beat cues;
- user expression and dynamics;
- section activity and articulation intent;
- ensemble timing state.

Outputs:
- shared beat/phrase reference;
- bounded section timing compensation;
- section dynamics and phrase shaping;
- articulation coordination;
- cohesion correction.

Neutral settings must preserve source event timing and pitches. Any timing compensation must be bounded, preserve event order and retain note-off pairing.

### Player state

Each player should hold only compact independent state:
- instrument profile and register;
- current/previous note and transition state;
- expression and excitation;
- articulation state;
- vibrato phase/rate/depth;
- bow/breath/strike energy proxy;
- bounded timing and timbral variation.

Variation is correlated and purposeful within a section, not independent random noise. Precision mode disables humanization without changing source events.

## 6. ARP articulation and ornament layer

In ORCH mode, ARP means articulation/ornament interpretation. It is not a second independent arpeggiator, clock or note-order generator.

It receives Tonnetz/source note intents and may produce bounded, traceable articulation subevents:
- legato and détaché;
- staccato and spiccato;
- trill and turn;
- grace note;
- tremolo.

Ornaments are opt-in. Default probability and density are zero. Every generated subevent links to its parent source event. It must remain within the parent's duration intent, obey instrument capability/range, avoid collisions and fit a bounded event budget. Bypass reproduces the unembellished source stream.

The planner is not itself an acoustic model. Instrument DSP later maps tags to bow, breath, reed, lip, hammer, pluck or percussion excitation.

## 7. Event model and real-time contract

Use one canonical event representation for composition, orchestration, performance and synthesis.

Required metadata includes:
- absolute target audio frame;
- optional musical tick;
- event type;
- source-event, parent-event and note ownership IDs;
- explicit duration intent;
- pitch/velocity/channel/part;
- section/player/lane;
- articulation/controller metadata and priority.

Rules:
- deterministic ordering by absolute target frame;
- stable ordering for equal-frame events;
- wrap-safe frame comparison;
- reliable note-on/off pairing, including overlapping same-pitch notes;
- bounded queue and documented overflow behavior;
- tempo conversion and event generation outside the audio callback;
- no heap allocation, blocking locks, file I/O or synchronous logging in the audio callback.

The current portable implementation uses a fixed 128-entry timestamp min-heap. Producer calls are serialized. This is not a cross-core lock-free contract; second-core event production requires a separately designed and tested synchronization boundary.

## 8. CPU-conscious synthesis

Separate work by rate:

| Rate | Responsibilities |
|---|---|
| Control | Conductor, phrase interpretation, player-state updates, modulation targets and UI parameter mapping |
| Event | Note transitions, allocation, articulation planning and bounded scheduling |
| Audio | Oscillator/source generation, envelopes, excitation, resonators, panning, mixing and shared effects |

The first sound engine is a hybrid:
- shared read-only waveform/coefficient tables;
- compact per-voice phase, envelope and lifecycle state;
- limited additive/spectral shaping;
- deterministic transient/noise excitation where useful;
- selective resonators/waveguides only when listening tests justify cost;
- shared section and master processing.

Do not share oscillator phase or amplitude envelope across simultaneous notes. Share tables and common processing where musically correct. Avoid floating-point analysis and expensive decision logic in the sample loop.

### Profile-aware envelopes

Sustained strings, winds, brass and organ should use attack / optional hold / decay / sustain / release. Plucked and struck instruments should use a one-shot attack/decay contour, with note-off able to damp the remaining tail. CC2 is excitation pressure (breath/bow/strike); CC11 is expression level after excitation. They are independent controls and neither is a duplicate ADSR control. The current implementation maps MIDI values 0–127 to Q15 and keeps the two controls independent; it does not yet implement breath-dependent pitch, vibrato or timing behavior.

## 9. Shared stereo orchestral reverb

Reverb is a first-class shared mix-stage subsystem, never a per-player insert.

- Section sends (strings, winds, brass, percussion) feed one shared stereo reverberator.
- The dry path remains independent and continuously available.
- Left/right late-field paths must be decorrelated; duplicated mono wet output is not the target design.
- Controls include pre-delay, decay/RT60, damping, room size, width, wet and section sends.
- Parameter changes are smoothed; live delay memory is never cleared/resized by a knob movement.
- Normal bypass stops new input but lets the tail decay; hard bypass is an explicit CPU/emergency mode.
- Reverb memory is reserved before setting voice targets.

The planning ceiling is **64 KiB in the large pool**, shared by the whole orchestra. The preferred prototype donor is the Clouds Griesinger/Dattorro topology; the existing HAWK CHUA FDN is the FM1-native A/B reference. Exact code, pre-delay and CPU cost remain unimplemented/unmeasured in this repository. See [REVERB_DESIGN.md](REVERB_DESIGN.md), [REVERB_SOURCE_REVIEW.md](REVERB_SOURCE_REVIEW.md) and [DSP_BUDGET.md](DSP_BUDGET.md).

## 10. Graceful quality scaling

Under load, shed optional detail in this order:
1. nonessential visual updates and analysis;
2. optional ornament density;
3. player micro-variation detail;
4. optional transient/noise and secondary resonators;
5. optional modulation/diffusion or oversampling.

Never sacrifice source-note integrity, event ordering, note-off delivery, pitch correctness, dry signal stability or audio deadlines to preserve optional detail.

## 11. FM1 platform boundary

The platform adapter owns boot, board support, MIDI/USB/BLE ingress, controls, codec, DMA and output. The portable ORCH engine must not depend on FM1 registers or UI headers. The adapter passes timestamped events and calls the render interface.

The inspected AC79 reference uses stereo I2S, double-buffered DMA, nominal 44.1 kHz, 128-frame DMA half-buffers and 32-frame render/control blocks. The corresponding approximate budgets are 2.90 ms per DMA half and 0.73 ms per control block. The reference linker configuration declares 72 KiB small RAM and a 360 KiB large pool. These are configuration facts, not guarantees for every board/build. See [DSP_BUDGET.md](DSP_BUDGET.md).

The ORCH repository is the central home for product architecture, portable engine, tests and resource decisions. Current FM1 platform/flashable integration remains in [HAWK CHUA, orch/first-engine](https://github.com/Plieuw/hawk-chua/tree/orch/first-engine). This integration boundary must remain explicit; a HAWK CHUA artifact is not a standalone ORCH release.

## 12. Implementation status and roadmap

For the precise current implementation inventory and workflow evidence, see [PROJECT_STATUS.md](PROJECT_STATUS.md).

Milestone order:
1. Keep the portable event and note-ownership contract deterministic.
2. Complete serialized ingress for live MIDI, Tonnetz and external/legacy sequences.
3. Add minimal conductor and compact player-state models.
4. Refine instrument-family excitation and profile-aware envelopes.
5. Implement the shared stereo reverb within its protected 64 KiB reserve.
6. Wire the simple FM1 UI, modulation matrix and complete scene/preset persistence.
7. Measure the exact firmware on physical FM1 hardware: worst-case render time, DMA misses, CPU, stack, linker map, voice steals and stable polyphony.

A feature is not complete because it compiles. It must pass its relevant tests, build in the selected firmware environment, preserve note lifecycle and real-time safety, and—where performance claims are made—be measured on physical FM1 hardware.

**Guiding rule: the musician directs the music; ORCH makes the ensemble perform it.**
