# ORCH UI implementation plan

Status: implementation plan for the FM1 interface. This is a design/agent handoff, not a claim that the UI is already wired to the engine.

## 1. Design authority and scope

The visual reference is documented in [ORCH UI visual specification](ORCH_UI_VISUAL_SPEC.md), with six 240 × 124 SVG screen previews. These are design assets, not firmware screenshots.

This plan follows the existing simple FM1 interaction contract in `Plieuw/hawk-chua`, branch `orch/first-engine`, file `docs/ORCH_UI_SIMPLE.md`. That document is the starting point for the ORCH interface. The six-page model below deliberately preserves its small control surface and existing FM1 interaction model.

ORCH needs **six musical pages**, not a separate page for every instrument, section, articulation or effect. The existing global MIDI/GLO page remains a platform page and is not counted as an ORCH musical page.

Keep the existing physical page buttons, four encoders, SELECT, PRESETS, PLAY and SAVE. Do not introduce a new menu system, touch-only interaction, nested modal navigation or a large parameter matrix. Keep the legacy HAWK CHUA UI and preset behavior unchanged when `FELUCCA_ORCH=0`.

The ORCH interface should look and feel like a compact orchestral instrument: a conductor's desk, score, section seating and shared concert space. It must not look like a generic subtractive synthesizer with renamed controls.

## 2. Page count and information architecture

Six ORCH pages cover the current engine architecture:

| Page | Architectural owner | Main purpose |
|---|---|---|
| ORCH HOME | Orchestra / conductor / allocator | Ensemble overview, select part and instrument preset |
| PART | Part / section / divisi model | Instrument register, section placement and range |
| ENVELOPE | Instrument profile / player voice | Profile-aware ADSR for the selected part |
| PERFORMANCE | Conductor / player / articulation | Expression, excitation, articulation and realism |
| TONNETZ | Composition / event source / arp pattern | Harmonic path, four lanes, sequence and arp-pattern control |
| SPACE | Section mixer / shared reverb | Shared room and section sends |

The existing GLO/MIDI page remains available for transport, channels and clock. It is not a seventh ORCH page. Diagnostics are summarized on HOME; do not create a diagnostics page for the first interface pass.

### Navigation mapping

Use the existing page-button scan and LED behavior. Proposed ORCH mapping:

- HOME → ORCH HOME
- EDIT → PART
- ENV → ENVELOPE
- LFO → PERFORMANCE
- SEQ → TONNETZ path focus
- ARP → TONNETZ pattern focus
- FX → SPACE
- GLO → existing MIDI page

SEQ and ARP are two direct focuses of the same TONNETZ page, not two extra pages. The Tonnetz lanes and current harmonic state remain visible in both focuses. This preserves the six-page model while making the existing chord-arpeggiator and sequence engine accessible without a new navigation layer. Confirm the exact button labels/scan codes against the target firmware before wiring; do not change the legacy mapping outside the ORCH build.

## 3. Page contracts


### MIDI / GLO page — orchestral drum kit

The existing GLO/MIDI platform page remains the entry point for channel configuration; do not add a seventh ORCH musical page. Show MIDI channel 10 as **ORCH DRUM KIT** with a compact key-to-instrument legend or current-hit label. The four HOME orchestral parts remain melodic parts; channel-10 drum notes are dispatched to the dedicated drum-kit adapter and use the caller-assigned percussion part/bus. The drum kit is a grouped instrument set, not 13 extra melodic parts and not 13 new UI pages.

The kit map is defined in [INSTRUMENT_CATALOGUE.md](INSTRUMENT_CATALOGUE.md). GM1-compatible keys are used where they match the orchestral kit; keys 82–86 are documented ORCH extensions for pitched percussion. The renderer must make those extension keys visually distinct from the GM1 range.

### 3.1 ORCH HOME — conductor's desk

**Purpose:** show the state of the whole ensemble at a glance and make the common action—choosing a part/preset—immediate.

Four compact rows, fixed in orchestral register order:

1. Bass
2. Cello
3. Viola
4. Violin

Each row shows the part name, instrument preset, register, part level and live active-voice meter. Show the total voice-pool pressure and voice-steal count as secondary status, not as the main visual.

Encoder jobs:

1. Select part
2. Select instrument preset
3. Select register
4. Part level

Use a compact conductor cue / downbeat indicator and a restrained activity pulse. Do not animate the whole screen continuously when nothing is playing.

### 3.2 PART — seating and register

**Purpose:** assign the selected part to its musical seat and keep its playable range understandable.

Encoder jobs:

1. Select part
2. Section position / pan
3. Range low
4. Range high

Visual: a compact stage/seating map and a horizontal keyboard/register strip. Show the selected part's range against the full MIDI range; warn visibly if low/high are inverted or outside the instrument profile. Do not create a separate page for every instrument or player.

The four Tonnetz source lanes remain distinct from the four initial orchestral parts. Lane-to-part assignment is shown here or on the TONNETZ lane focus, but the UI must not imply that a lane is a fixed DSP voice.

### 3.3 ENVELOPE — player response

**Purpose:** adjust how the selected instrument preset responds over a note's lifetime.

Encoder jobs:

1. Attack
2. Decay
3. Sustain
4. Release

Show a readable ADSR contour and numeric values in musical time/level units. The curve should use the selected instrument's profile as its default. SELECT is the secondary Hold action where supported.

Do not expose a bank of 128 low-level synthesis parameters. The page exposes four meaningful envelope controls; reset-to-profile restores the preset's natural response.

### 3.4 PERFORMANCE — expression and articulation

**Purpose:** direct how the selected part performs, rather than edit oscillator internals.

Encoder jobs:

1. Expression (CC11)
2. Excitation / breath-energy (CC2, profile-aware)
3. Articulation
4. Realism / ensemble looseness

CC11 and CC2 remain independent. CC2 must adapt to the selected instrument profile: bow/excitation for strings, breath for winds, pressure/energy for brass, and an appropriate strike/roll response for percussion. Do not label CC2 as breath for every instrument.

Articulation options are family-aware and must not offer unsupported techniques. Ornament probability/density defaults to zero. A neutral/bypass setting must preserve the source notes and timing. Show phrase/dynamic contour as the main visual, with a small articulation indicator.

### 3.5 TONNETZ — harmonic score and pattern

**Purpose:** make the Tonnetz path and its four voices visible as the musical score source.

Keep four persistent lanes: bass, tenor, alto and soprano. Each lane shows its assigned part, register, note movement and activity. The harmonic path is a connected sequence of Tonnetz transformations:

- P — Parallel
- L — Leittonwechsel
- R — Relative
- HOLD — retain current harmony

SEQ focus encoder jobs:

1. Select lane
2. Select/edit P/L/R/HOLD path step
3. Velocity / accent
4. Gate

ARP focus uses the same screen and lane display, with the existing ARP button selecting pattern focus. Encoder jobs become:

1. Select lane mask / participating voices
2. Pattern (as played, up, down, up/down, rotate)
3. Rate
4. Gate / octave span (use SELECT to alternate the fourth encoder's bounded sub-control if both values are needed)

PLAY starts/stops the active Tonnetz sequence or arp pattern. PRESETS loads a complete ORCH scene; it must not become a hidden pattern-only preset bank. The pattern changes note order/timing only; it must not reharmonize the Tonnetz path. Keep the ornament/trill transformer separate from the chord arpeggiator.

The first four-note voicing can be shown as four voice-leading lines. The planned next refinement is common-tone retention, minimum movement and no voice crossing; the UI should display actual generated pitches rather than imply an inversion the engine has not calculated.

### 3.6 SPACE — shared concert room

**Purpose:** control one shared stereo orchestral room and the placement of sections within it.

Primary encoder jobs:

1. Room / size
2. Decay
3. Damping
4. Wet

Show one room/tail visualization and a dry/wet meter. Use SELECT to switch the same page into section-send focus, with four sends for strings, woodwinds, brass and percussion. The room remains shared; do not expose one reverb instance per player.

A normal bypass stops new input but lets the existing tail decay. A hard bypass may be available only as an explicit CPU-saving action. Parameter changes must be smoothed and the dry path must remain independent.

## 4. Visual language: orchestral, not generic synth

Use a restrained concert-hall / printed-score language, adapted to the FM1's small LCD:

- Background: deep concert-hall charcoal/navy; primary text: warm score ivory; accent: muted brass/gold.
- Use consistent, restrained section colors: strings = warm burgundy, woodwinds = blue-green, brass = brass/gold, percussion = muted rust. Keep text contrast high; color is never the only status cue.
- Score/staff lines, bar divisions, phrase arcs and voice-leading curves are the recurring visual grammar.
- HOME resembles a conductor's desk with four section/part rows and a downbeat cue.
- PART uses stage seating and register/range.
- ENVELOPE uses a clean musical contour, not a generic synth knob cluster.
- PERFORMANCE uses phrase/dynamic arcs and family-appropriate articulation marks.
- TONNETZ uses the harmonic lattice/path plus four score lanes.
- SPACE uses a stage/room placement sketch and one shared stereo tail.
- Use familiar, readable instrument names and compact labels. Avoid ornamental pseudo-notation that makes values hard to read.

Motion should be sound-reactive and meaningful: downbeat, active voice, phrase swell, articulation onset and reverb tail. Use the existing UI frame/update budget; do not add expensive geometry, full-screen particle effects or per-frame DSP analysis. When idle, the interface should be calm and legible.

## 5. Hardware and software constraints

- Existing FM1 LCD canvas is documented as up to 240 × 124 pixels; design at that size first.
- Keep four encoder jobs stable and visible on every page.
- UI reads engine state through public getters/stats and writes through bounded control APIs.
- UI runs in the main/control loop only. No UI drawing, allocation, logging or parameter parsing in the audio callback.
- Do not let UI code write engine structs directly.
- No heap allocation for page changes or screen updates.
- Keep all controls in the existing 0–127 hardware domain where appropriate, but do not expose 128 parameters. Each page presents only its four meaningful controls.
- Preserve the dry audio path and the reserved shared-reverb memory/CPU budget.
- Compile the ORCH page branch only under `FELUCCA_ORCH`; legacy HAWK CHUA page and preset semantics must remain unchanged when disabled.
- Version ORCH scenes separately. A scene stores part presets, register/range, part levels/pan, envelope overrides, Tonnetz path and lane mapping, arp pattern, performance/articulation settings and shared-room parameters/sends.

## 6. Required engine/UI API boundary

The UI must call stable public APIs, not access engine internals. Before wiring pages, expose or confirm:

- Read-only part/section/instrument metadata and active voice counts.
- Read-only allocator stats: total active voices, per-part active voices, steals and overload state.
- Set/get instrument preset and register/range per part.
- Set/get profile-aware ADSR per part and reset-to-profile.
- Set/get CC11 expression and profile-aware CC2 excitation.
- Set/get articulation and realism controls with capability queries.
- Set/get Tonnetz path, lane assignment, velocity and gate.
- Set/get arp-pattern focus, mode, rate, gate, octave span and lane mask.
- Set/get shared room parameters and four section sends.

Any missing API is an engine task, not a reason for UI code to mutate structs.

## 9. Encoder interaction milestone

The HAWK CHUA integration branch now routes ORCH page encoders through a dedicated main-loop control function in `firmware/src/orch_ui.c`:

- HOME: encoder 1 selects one of the four parts; encoder 2 cycles the selected part's instrument preset and calls `orch_set_instrument()`.
- PART: encoder 1 selects the part; encoder 2 also changes its instrument profile. Its stage-range graphic reads the instrument's actual profile range through `orch_get_instrument_range()`.
- ENVELOPE: all four encoders edit Attack, Decay, Sustain and Release through `orch_get_part_envelope()` / `orch_set_part_envelope()`. The public `ORCH_ENVELOPE_MAX_MS` limit is shared by engine and UI.
- PERFORMANCE: encoder 1 controls CC11 expression; encoder 2 controls CC2 excitation; encoder 3 selects the part. Both controls use `orch_set_player_expression()` and `orch_set_player_breath()`. The meters now reflect the UI-controlled values.
- Other encoders on these pages are intentionally not mapped to fake controls. Range/pan, articulation/realism, Tonnetz lane/path/gate, room parameters/sends and scene storage remain pending until matching public engine APIs exist.

The changes are committed on `Plieuw/hawk-chua:orch/first-engine`. Host CI passed on commit `f20874ee9d9901e5654daaae8a88ebb1879d9394`; the later visual-meter refinement is commit `9c7f46863f9ab8ff3c9f0653442c5e0671d053ae` and awaits its own CI result. The full JieLi target build is still running for the earlier commit, so do not mark the latest renderer as firmware-build verified yet.

## 8. Firmware renderer progress

A first native LCD rendering pass is now committed on `Plieuw/hawk-chua`, branch `orch/first-engine`:

- `firmware/src/orch_ui.c` contains the six lightweight screen renderers.
- `firmware/src/ui.c` routes ORCH builds through that renderer under `#if FELUCCA_ORCH`; the legacy drawing path remains the fallback.
- Existing page IDs are reused for the initial visual pass: HOME (0), PART via EDIT (11), ENVELOPE (1), PERFORMANCE via LFO (8), TONNETZ via SEQ (9) / ARP (6), SPACE via FX (2). GLO/MIDI remains on its existing page.
- HOME reads `orch_get_stats()`; ENVELOPE reads `orch_get_part_envelope()`. All rendering stays in the main UI loop.

**Scope warning:** this is a visual renderer milestone, not complete ORCH interaction. The page-specific encoder controls, instrument preset browsing, selected-part/range/pan setters, CC11/CC2 controls, Tonnetz lane/path/ARP focus, shared reverb controls and scene persistence still require public engine APIs and input routing. The renderer's footer labels are not yet wired to those actions. See the [firmware branch UI contract](https://github.com/Plieuw/hawk-chua/blob/orch/first-engine/docs/ORCH_UI_SIMPLE.md).

The host-test workflow passed for the renderer-routing commit, but that workflow does not validate the full JieLi firmware build or LCD behavior. The renderer was subsequently corrected to use the existing rectangular LCD primitive; a fresh full target build is still required. No FM1 hardware test has been performed.

## 7. Agent work split — avoid overlapping edits

### Agent A — UI navigation and page shell
Owns the ORCH-only page routing, encoder focus, button/LED mapping and page-level layout in the FM1 UI branch. Keep the legacy UI path unchanged. Coordinate API names with Agent B before wiring.

### Agent B — engine-facing control API
Owns public getters/setters, part metadata, allocator telemetry and scene-state structures. No display drawing or page navigation. Must not change Tonnetz musical semantics while exposing controls.

### Agent C — page visuals
Owns drawing functions for HOME, PART, ENVELOPE, PERFORMANCE, TONNETZ and SPACE, using the agreed visual language and existing LCD primitives. No engine internals or control-state ownership. Keep rendering bounded and static fallbacks readable.

### Agent D — tests and integration audit
Owns host tests for page mapping/control ranges, ORCH/legacy compile separation, scene round-trip and UI screenshot checks. Tests must verify that ORCH UI is inert when `FELUCCA_ORCH=0` and that no legacy preset mapping changes.

### Integration owner
Owns merge order and final firmware build. Merge API contracts first, page shell second, visuals third, tests continuously. Do not let multiple agents edit `ui.c` simultaneously; isolate drawing into ORCH-specific files and keep a small, single-owner integration point.

## 8. Implementation order and exit criteria

1. **Audit current branch:** record exact LCD dimensions, button scan codes, encoder ranges, page routing and current ORCH compile flag. Confirm the mapping above before changing input semantics.
2. **Freeze the page/API contract:** land this document and agree public API names with engine work.
3. **Build the page shell:** six pages, four encoders, button LEDs and ORCH/legacy compile guard; placeholders only.
4. **Wire HOME and PART:** part selection, preset selection, register/range, per-part voice meters and allocator stats.
5. **Wire ENVELOPE and PERFORMANCE:** profile defaults, CC11, profile-aware CC2, articulation capabilities and realism.
6. **Wire TONNETZ:** persistent four lanes, path focus and ARP focus; preserve note/event IDs and PLAY transport semantics.
7. **Wire SPACE:** shared room controls and section sends.
8. **Add scene save/load:** versioned ORCH scenes; no legacy preset reinterpretation.
9. **Visual refinement:** section colors, score/stage/room motifs, restrained sound-reactive motion.
10. **Regression and hardware test:** host UI tests, screenshot inspection, legacy build, ORCH firmware build, LCD update timing, control responsiveness and audio callback isolation.

Definition of done:
- Six ORCH musical pages are reachable using existing FM1 controls.
- Every page has four clear encoder jobs and no hidden 128-parameter surface.
- Instrument selection is preset-first; detailed profile internals stay hidden.
- Tonnetz path, four lanes, sequence and chord arp remain distinct and musically traceable.
- Shared reverb and section sends are controlled from one SPACE page.
- HOME reports voice pressure and voice steals.
- UI never calls DSP or writes engine state directly.
- Legacy HAWK CHUA UI/presets behave identically when ORCH is disabled.
- All page interactions pass host tests and screenshot review; hardware timing is measured before release claims.

## 9. Current status and non-claims

The six-page interaction contract exists in the HAWK CHUA ORCH branch documentation, but it is not yet wired to the ORCH engine. The ORCH repository currently contains engine prototypes and host tests, not the finished LCD UI. The audit of `firmware/src/ui.c` on `Plieuw/hawk-chua:orch/first-engine` found no `FELUCCA_ORCH` references, so the compile-time isolation guard still has to be introduced. The existing renderer documents a 240 × 124 drawing canvas and a legacy page/button system; the ORCH plan must integrate through that system rather than assume a new display framework. This plan records the intended integration. It does not claim that any page, scene persistence or hardware interaction has already been implemented or tested.


## 10. Unified conductor UI binding (2026-12-16)

The six-page visual hierarchy now follows the current ORCH conductor/player/
section model. The uploaded six-panel concert-console reference is the
composition guide, while the actual FM1 renderer remains a one-page-at-a-time
240 × 124 interface.

The engine exposes a read-only `orch_conductor_status_t` through
`orch_conductor_get_status()`. The snapshot is intended for the main/control
loop and includes:

- orchestra-wide active voice count, voice steals and dropped events;
- per-player enabled state, family, preset, active notes and active voices;
- player expression and velocity scale, section expression/enabled state and
  divisi state;
- phrase role, previous phrase role, phrase transition, current/peak/carried
  tension and measure position.

The page binding is:

| UI page | Snapshot / control ownership |
|---|---|
| HOME | Four principal seats; aggregate active voices, steals and dropped events |
| PART | Selected player preset/family/range, enable and section/divisi status |
| ENVELOPE | Selected part's actual profile ADSR via envelope API |
| PERFORMANCE | Phrase role/transition/tension plus player and section expression; CC2 stays profile-aware |
| TONNETZ | Existing Tonnetz path, four lanes, sequence and ARP configuration |
| SPACE | Shared room state and section sends only; no per-player FX |

The current conductor supports up to eight virtual players while the reference
HOME composition shows four principal orchestral seats. These are different
concepts: HOME remains a readable four-seat overview, while PART/section focus
can inspect the additional virtual players. Do not silently truncate the
engine's player model or suggest that each Tonnetz lane is a fixed DSP voice.

Phrase role and transition are heuristic conductor interpretation. The UI
must show them as performance cues, not as verified score/cadence analysis.
When phrasing is bypassed, display neutral/bypass state rather than a stale
phrase label.

### Integration boundary and status

The status snapshot is implemented and host-test coverage checks its
per-player voice counts, preset/family identity and phrase-transition fields.
The six-page UI navigation/state model now lives in this repository at
`firmware/include/orch_ui.h` and `firmware/src/orch_ui.c`. It owns the six
screen identities, selected player, Tonnetz step and SEQ/ARP focus, and reads
the conductor through the read-only snapshot API. Host tests exercise its
navigation and data binding. The six SVG previews remain the visual reference.
A pixel-level FM1 LCD renderer and hardware input adapter are not yet present
in this repository; those are the next ORCH implementation layer, not a
reason to move the UI work into another repository.


## 11. Six-page UI model implementation

The UI model is now implemented in the ORCH firmware tree:

- `orch_ui_page_t`: HOME, PART, ENVELOPE, PERFORMANCE, TONNETZ and SPACE.
- `orch_ui_tonnetz_focus_t`: SEQUENCE and ARP remain two focuses within TONNETZ.
- `orch_ui_state_t`: current page, selected player, selected Tonnetz step and focus.
- `orch_ui_read()`: produces one coherent UI snapshot by combining UI selection
  state with `orch_conductor_get_status()`.

Navigation is bounded and allocation-free. Player selection wraps over the
conductor's configured player capacity; Tonnetz step selection is bounded by
the supplied active step count. Invalid page/focus values are ignored.
The model is deliberately independent of a particular LCD driver, so the
six-page UI, tests and visual contract remain owned by `/orch`. A future
FM1 display adapter will draw these six scenes using the target's native
primitives and call the model from its main/control loop only.


## 12. ORCH renderer and contextual encoder implementation (2026-12-16)

The ORCH repository now includes a platform-neutral six-page renderer:

- `orch_ui_display_t` supplies three host callbacks: RGB565 fill-rectangle, line and text drawing. The renderer does not depend on a particular LCD library and never enters the audio callback.
- `orch_ui_render()` draws the current page into a 240 × 124 logical canvas. The FM1 adapter must map these callbacks to the actual panel driver and confirm that this logical size matches the selected hardware revision.
- `orch_ui_read()` copies the live selected-part ADSR, Tonnetz root and step, ARP mode/gate/rate and selected player's CC2 excitation into the snapshot. Performance bars use live CC11 expression and CC2 excitation, not sample values.
- `orch_ui_adjust_encoder()` maps detents to bounded control-rate operations: HOME/PART player and preset focus, player enable and section divisi; ENVELOPE ADSR; PERFORMANCE CC11, CC2 and phrase enable; TONNETZ root, transform, step and gate; ARP mode, octave span, rate and gate.
- SPACE deliberately remains a visual shared-room page without active parameter adjustment. The current ORCH engine does not yet contain the shared reverb DSP/parameter state; the UI must not display pretend values or write non-existent room controls.

Example integration from the FM1 main/UI loop (not the audio callback):

```c
orch_ui_snapshot_t snapshot;
orch_ui_display_t display = {
    .context = lcd_context,
    .fill_rect = lcd_fill_rect_rgb565,
    .line = lcd_draw_line_rgb565,
    .text = lcd_draw_text
};

orch_ui_read(&ui_state, &conductor, &snapshot);
orch_ui_render(&snapshot, &display);

/* On a real encoder detent: */
(void)orch_ui_adjust_encoder(&ui_state, &conductor, encoder_index, detents);
```

This is the renderer and control contract, not yet a board-specific FM1 integration. This repository does not contain the FM1 LCD driver, button/encoder scan codes, legacy CHUA page router, or firmware build target. The adapter still has to be implemented in the actual FM1 platform repository, with an ORCH-mode guard so CHUA remains behaviorally unchanged when ORCH is disabled. Hardware rendering, encoder feel, frame timing and sound response remain unverified until that adapter is built and tested on the device. Host CI covers the renderer callbacks and contextual control mapping only.
