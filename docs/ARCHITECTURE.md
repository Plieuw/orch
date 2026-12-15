# ORCH Architecture and Implementation Plan

## 1. Product definition

ORCH is a human-directed, intelligent virtual orchestra for the M-VAVE FM1.

The musician remains responsible for composition and direction. ORCH's intelligence is interpretive: it improves the execution of supplied musical material without inventing notes, changing harmony, replacing parts or making autonomous compositional decisions.

The system should feel like a modern ensemble of players responding to a conductor—not a collection of unrelated synthesizer voices.

### Non-goals

- Autonomous composition or autonomous chord progression changes.
- Random timing or pitch deviations used as a shortcut for realism.
- A full acoustic physical simulation for every player.
- One complete independent synthesizer and effects chain per virtual musician.
- Assuming that desktop-class sample libraries or large machine-learning models can run on the FM1.

## 2. Functional architecture

### 2.1 Composition layer

Inputs may come from live MIDI, a user-authored sequence, the Tonnetz generator or an external sequencer.

Responsibilities:
- Preserve the exact source notes and their musical ownership.
- Represent harmony and tonal context as metadata, not as permission to rewrite notes.
- Provide phrase, bar, beat and subdivision positions.
- Expose optional harmonic context to articulation and orchestration rules.

The Tonnetz is the user-directed generative composition sequencer: it owns the selected harmonic path, chord transformations and ensemble voice-leading. ARP is the articulation/ornament engine downstream of Tonnetz, not a second independent arpeggio note-order generator. The user controls the Tonnetz path and the permissions/density of articulations. The conductor and player models must not silently change the selected harmony or principal pitches.

### 2.2 Orchestration layer

Assigns parts to instrument sections and player instances.

Responsibilities:
- Instrument range checks and configurable transposition.
- Section membership and divisi.
- Voice-leading continuity metadata.
- Player/voice allocation requests.
- Collision handling and explicit overload policy.

Keep orchestration decisions deterministic and inspectable. Do not silently drop notes when the requested arrangement exceeds available resources; report or apply a documented priority policy.

### 2.3 Conductor engine

The conductor is an interpretive coordinator, not a composer.

Inputs:
- User tempo and tempo map.
- Phrase boundaries and phrase role.
- User-supplied dynamics and expression.
- Section activity and articulation intent.
- Current ensemble timing state.

Outputs:
- Shared beat/phrase reference.
- Section-level timing compensation within strict limits.
- Dynamics envelopes and phrase shaping.
- Articulation coordination cues.
- Ensemble cohesion correction.

The conductor must not generate, delete, transpose or reharmonize notes. All timing changes are bounded and must preserve event order and note-off pairing.

### 2.4 Player performance models

Each virtual player owns a compact state, for example:

- instrument profile ID;
- current note and previous note;
- phrase position;
- articulation state;
- expression and dynamic response;
- vibrato phase/rate/depth state;
- breath or bow-energy proxy;
- bounded timing and intonation offsets;
- active transition state.

Player variation must be **correlated and purposeful**, not independent random noise. Players in one section share a common musical intention while retaining small stable differences. Expose a realism/precision control so the user can choose a tight modern ensemble or a looser humanized performance.

### 2.5 ARP articulation and ornament engine

In ORCH mode, ARP names the articulation layer, not a traditional arpeggiator. It receives Tonnetz note intents and emits bounded, traceable articulation subevents. Supported first-pass plans include legato, détaché, staccato, spiccato, trill, turn, grace note and tremolo. Ornaments are opt-in, instrument-capability filtered and linked to their Tonnetz parent event. They remain inside the source note's duration intent.



Treat this as a context-aware event transformer, not a second independent note generator.

Inputs:
- Original note events;
- instrument-family capabilities;
- previous and next note context;
- phrase position;
- rhythmic density;
- harmonic context;
- user articulation settings and probability.

Outputs:
- articulation tags and performance controls;
- optional ornament sub-events;
- transition requests;
- bow/breath/noise excitation controls.

Rules:
- Preserve the principal note and its duration intent.
- Never add ornaments unless enabled by the user or preset.
- Respect instrument range, speed and polyphony.
- Avoid ornaments that collide with adjacent notes or exceed the event budget.
- Make ornament density and complexity adjustable per section.
- Provide a bypass that reproduces the unembellished source events.

Initial articulation vocabulary:
- Strings: legato, détaché, staccato, spiccato-like short notes, tremolo, pizzicato, measured trills and grace-note turns.
- Woodwinds: legato, tongued attacks, breath/noise shaping, measured trills and grace notes.
- Brass: tongued attacks, legato transitions, accents and controlled falls only if explicitly supported by the model.
- Percussion: attack/decay profiles and rolls where supported.

These are performance behaviors, not claims that the first synthesis prototype will reproduce every acoustic technique convincingly.

## 3. Event model and timing

Use a single canonical musical event representation across composition, orchestration and performance.

Suggested fields:
- absolute musical tick or high-resolution beat position;
- target sample time (resolved close to rendering);
- note-on / note-off / controller / articulation event type;
- pitch, velocity and channel/part;
- part ID, section ID and player ID;
- phrase and bar metadata;
- source-event ID for traceability;
- priority and optional ornament-parent ID.

Requirements:
- Use a monotonic clock and deterministic event ordering.
- Pair note-on and note-off reliably, including overlapping same-pitch notes.
- Handle tempo changes without discontinuities.
- Schedule events ahead of the audio deadline.
- Keep UI and MIDI input out of the real-time audio callback.
- Use bounded queues and define overflow behavior.
- Never allocate memory, block on a mutex, log synchronously or perform file I/O in the audio callback.

The exact tick resolution and queue sizes should be selected after inspecting the existing firmware timing model.

## 4. CPU-conscious DSP strategy

### 4.1 Separate rates

**Control rate:** conductor decisions, player-state updates, phrase analysis and modulation target calculation. Run at a bounded interval or on relevant events.

**Event rate:** note transitions, articulation decisions, ornament scheduling and allocator updates.

**Audio rate:** oscillator rendering, envelopes, filters, resonators and mixing. Keep this path deterministic and bounded.

Do not run expensive harmonic analysis or random decision logic per sample.

### 4.2 Shared versus per-player work

Share where the result is genuinely common:
- wavetable banks and read-only spectral tables;
- common tempo/phrase clock;
- global or section modulation sources;
- shared reverb/delay and ensemble processing;
- coefficient tables and lookup data.

Keep independent where musical identity requires it:
- note phase and pitch;
- amplitude envelope;
- note lifecycle and note-off;
- articulation state;
- per-player expression and vibrato state;
- per-player transition state.

Do not share a single oscillator phase or envelope across simultaneous notes.

### 4.3 Initial synthesis strategy

Start with a hybrid, low-cost sound engine:
- bandlimited wavetable sources for stable harmonic foundations;
- additive or spectral weighting for instrument-family tone shaping;
- small noise/transient components for bow, breath and attack character;
- selective lightweight resonators or waveguides only where listening tests justify their cost;
- shared effects after section or master mixing.

Avoid full physical modeling as the default for every voice. Add complexity only when profiling and listening tests show a clear benefit.

### 4.4 Shared orchestral reverb (reserved subsystem)

Reverb is a first-class shared part of the audio architecture, not a per-player insert.

- Route each instrument section to a small number of send buses (for example, strings, winds, brass and percussion).
- Sum sends into one shared stereo reverberator after section-level tone shaping and before final output.
- Keep the dry path independent and continuously available; wet processing must never be able to mute or destabilize the direct signal.
- Provide pre-delay, decay/RT60, high-frequency damping, room size, stereo width and wet level. Section send levels control placement and depth.
- Use early-reflection taps plus a diffused late tail when the measured budget permits. The first implementation may use a low-cost Moorer/Freeverb-style network; consider a compact feedback-delay network only after profiling.
- Decorrelate left/right delay paths. A mono reverb output duplicated to both channels is not an acceptable final stereo-space design.
- Keep reverb state and delay memory shared. Never instantiate a full reverb per virtual player.
- Parameter changes must be smoothed; changing room size or decay must not clear delay memory or create clicks.
- A normal bypass stops new input entering the reverb but lets the existing tail decay. A separate hard bypass may be offered for emergency/CPU-saving use.
- Reserve a measured CPU and RAM allowance for reverb before setting the maximum simultaneous player count. Do not spend the entire budget on voices and then treat reverb as an afterthought.

The exact topology, sample rate, delay lengths, numeric memory allocation and CPU allowance are platform-dependent and must remain provisional until the selected FM1 firmware target is inspected and profiled.

### 4.4 Graceful quality scaling

Define explicit quality tiers, but preserve musical correctness in every tier.

- Economy: fewer optional resonators, simplified modulation and reduced effect complexity.
- Standard: normal instrument shaping and player variation.
- Expressive: richer transitions, vibrato detail and additional articulation layers.

Under load, degrade in this order:
1. optional visual updates and nonessential analysis;
2. optional ornament density;
3. optional per-player micro-variation detail;
4. expensive secondary resonators/effects;
5. optional oversampling or high-cost shaping, if present.

Never sacrifice event ordering, note-off delivery, audio buffer deadlines or pitch correctness to preserve ornament detail.

## 5. Conductor behavior

The conductor should be a compact deterministic control system, not an AI model.

Suggested modules:
- Beat/tempo follower: follows the user's clock or tempo map.
- Phrase interpreter: reads explicit phrase markers and optional note-density cues.
- Dynamics shaper: interpolates user-directed section dynamics.
- Section coordinator: aligns attacks/releases and phrase transitions.
- Cohesion controller: applies bounded timing corrections based on section state.

Default behavior should be conservative: follow the score/sequence precisely. Humanization and expressive shaping are adjustable layers, never mandatory randomization.

## 6. Instrument and section model

Represent instrument identity as data-driven profiles rather than hard-coded branches.

A profile may specify:
- playable range and preferred range;
- transposition;
- attack/release characteristics;
- supported articulations;
- oscillator/table selection;
- harmonic-shaping parameters;
- noise/transient balance;
- resonator configuration;
- vibrato behavior;
- CPU cost class.

Initial development should focus on a convincing string-section prototype, then extend the same interfaces to woodwinds, brass and percussion. Do not claim a complete orchestra until each family has been implemented and tested.

## 7. Voice allocation

Use a central allocator shared by all parts.

Requirements:
- correct note-on/note-off ownership;
- support overlapping same-pitch notes;
- section and part priorities configured by the user/preset;
- predictable voice stealing with short, controlled release where possible;
- optional divisi distribution;
- telemetry for active voices, steals and overloads.

The maximum voice count is a measured firmware/hardware result, not a fixed assumption in this architecture. First establish the current FM1 baseline and then set realistic targets.

## 8. Proposed repository structure

```text
/
  README.md
  docs/
    ARCHITECTURE.md
    DSP_BUDGET.md
    EVENT_MODEL.md
    TEST_PLAN.md
  design/
    instrument-profile.schema.json
  src/
    composition/
    orchestration/
    conductor/
    players/
    articulation/
    scheduler/
    voice/
    dsp/
    platform/
  tests/
    unit/
    integration/
    audio/
```

This is a target structure, not a claim that these directories or implementations already exist.

## 9. Development milestones

### M0 — Establish the real hardware baseline
- Identify exact FM1 board/chip revision and current firmware base.
- Inspect audio callback, sample rate, block size, DMA and memory layout.
- Measure idle CPU and a simple oscillator/envelope voice.
- Confirm available RAM/flash and existing MIDI behavior.
- Record reproducible profiling procedure.

**Exit criteria:** documented hardware facts and a repeatable baseline test.

### M1 — Deterministic event and scheduler core
- Define event types and ownership.
- Implement bounded event queue.
- Test tempo changes, overlapping notes and note-off correctness.
- Prove no dynamic allocation or blocking in the audio callback.

**Exit criteria:** deterministic scheduler tests pass.

### M2 — Minimal conductor
- Follow external/user tempo.
- Apply explicit phrase and dynamics cues.
- Add bounded section coordination.
- Default to zero humanization.

**Exit criteria:** output follows source events exactly when expressive controls are neutral.

### M3 — Player state
- Add data-driven player profiles.
- Add stable, bounded per-player differences.
- Add section-level common expression.
- Add precision/realism control.

**Exit criteria:** multiple players sound distinct without losing ensemble cohesion.

### M4 — Articulation engine
- Add articulation tags and transition state.
- Add optional, range-safe ornaments.
- Add per-section density and bypass.
- Verify note lifecycle under dense passages.

**Exit criteria:** ornaments are optional, deterministic under a fixed seed and never break note-off behavior.

### M5 — Tonnetz and sequencer integration
- Connect generated/user-authored parts through the same event model.
- Preserve traceability to source notes.
- Keep harmonic context available to performance rules without hidden note rewriting.

**Exit criteria:** Tonnetz and external MIDI use the same orchestration/performance pipeline.

### M6 — First sound prototype
- Build one string-family patch.
- Add bow/noise proxy and expressive spectral shaping.
- Add shared section effects.
- Compare CPU, memory and listening quality at increasing polyphony.

**Exit criteria:** repeatable hardware measurements and documented limitations.

### M7 — Expand and optimize
- Add further string registers, then woodwinds, brass and percussion.
- Profile each family and combined arrangements.
- Validate quality scaling and overload behavior.

## 10. Test plan

Functional:
- note-on/note-off pairing;
- repeated and overlapping same-pitch notes;
- sustain and controller interactions;
- tempo changes and clock loss/recovery;
- dense ornament passages;
- section mute/solo and divisi;
- deterministic replay.

Real-time:
- worst-case audio-block execution time;
- missed deadlines and underruns;
- queue high-water marks and overflow;
- stack and heap use;
- voice-steal counts;
- CPU by instrument family and quality tier.

Musical:
- neutral mode matches source timing and pitches;
- section attacks remain coherent;
- humanization is bounded and controllable;
- phrase shaping follows user cues;
- ornaments respect instrument range and phrase context;
- bypass restores the original unembellished performance.

### Platform audit note

The current FM1-specific reference is `Plieuw/fm1pokoe` / `Plieuw/hawk-chua`, not the separate Eurorack `himalias` project.

Verified from the inspected FM1 source:
- The platform is the JieLi AC79 family, with a second core available (the source documents core-1 reliability caveats and guarded job hand-off).
- Audio output is stereo I2S (ALNK0) to the external codec, using double-buffered DMA.
- The reference `fm1pokoe` core configuration declares nominal `FS=44100` (the I2S clock is documented at approximately 44,117.6 Hz), `HALF_FRAMES=128` (about 2.9 ms per half-buffer) and `CTL=32` (about 0.7 ms per control/render block).
- Its current synth baseline declares `NVOICE=4`; this is a project-level voice setting, not a proven silicon maximum.
- The linker map reserves 72 KiB for RAM `.data/.bss` and 360 KiB for the large `.pool` region. Delay lines and other large audio buffers belong in the pool, not the small interrupt-touched RAM.
- The audio ISR already measures render time and load, and the engine has overload/lightening behavior. ORCH must respect the same DMA half-buffer deadline and leave headroom.

The separate `Plieuw/himalias` source is for an ATSAMD51J20A Eurorack module at approximately 47.619 kHz; it is a DSP reference only and must not supply FM1 platform assumptions.

## 11. Open engineering questions

These must be answered by repository/firmware inspection before implementation:
1. Which FM1 chipset and board revision is the target?
2. Which firmware base and audio engine are being used?
3. What sample rate, block size and audio scheduling model are active?
4. What is the measured baseline voice count and worst-case CPU headroom?
5. Which MIDI inputs and clock sources must be supported?
6. Which existing oscillator, envelope, filter and FX modules can be reused safely?

## 12. Acceptance principles

A feature is not complete because it compiles. It must:
- build in the selected firmware environment;
- pass functional and regression tests;
- be profiled on real FM1 hardware;
- document CPU and memory cost;
- preserve note lifecycle and real-time safety;
- have a musical A/B test demonstrating its benefit.

The guiding rule: **the user directs the music; ORCH makes the players perform it convincingly.**


## 11. Current implementation alignment

The canonical event record and fixed 128-entry timestamp min-heap are defined in [EVENT_MODEL.md](EVENT_MODEL.md) and implemented in `firmware/src/orch_event.c`. The standalone renderer consumes it at absolute target frames. The HAWK CHUA ORCH branch now compiles the Tonnetz, ARP articulation and sequence scheduler modules; the SEQ control path seeds Tonnetz from held notes and follows the existing internal/MIDI clock. A successful latest JieLi firmware build and device validation are still required before this is a verified active FM1 path.

M1 remains **in progress** until the latest firmware build succeeds and note ownership is tested end-to-end for live MIDI, Tonnetz/ARP, external MIDI and user-authored parts. The timestamp heap accepts out-of-order submissions and orders them by frame; all producer calls remain serialized on the FM1 audio core. Only after target validation should M2 conductor work become the next implementation milestone.

The first-pass timbral profiles are provisional sketches, not finished acoustic models. ARP articulation is selected from instrument-family capability, Tonnetz context and user settings; it preserves the parent note's duration intent and never changes the Tonnetz harmony or principal pitch.
