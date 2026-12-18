# Canonical ORCH UI port and page model

**Canonical repository:** `Plieuw/orch`  
**Integration base:** `fm1-integration`

This document describes the current portable UI contract. The eight-page model
is authoritative; older six- and seven-page descriptions are historical.

## Repository ownership

- `Plieuw/orch` owns the portable orchestra engine, musical logic, transport,
  UI model, renderer, logical LED frames and host tests.
- The FM1 platform layer owns the JieLi target, audio DMA, LCD primitives,
  physical key/encoder scanning, key LEDs, MIDI/BLE plumbing and storage.
- The platform adapter must remain thin and must not become a second source of
  musical truth.
- Do not infer physical scan codes, LED wiring or encoder scaling from labels.
  Confirm them against the exact target firmware before mapping.

## Canonical page map — eight screens

| Page | Purpose | Primary controls |
|---|---|---|
| 01 HOME | Eight-part orchestra overview, preset identity and voice activity | Part, preset, pan/section and ensemble status |
| 02 PART | Selected instrument, playable range and section placement | Part, section/pan, range low/high |
| 03 ENVELOPE | Instrument-profile response | Attack, decay, sustain, release |
| 04 PERFORMANCE | Expression and instrument-aware excitation/articulation | CC11, CC2, phrase depth, base dynamics |
| 05 TONNETZ / SEQ | Harmonic path and sequence | Root, P/L/R/HOLD transform, step, velocity/gate |
| 06 ARP | Independent traversal of current Tonnetz/SEQ material | Pattern, rate/subdivision, octave span and gate |
| 07 SPACE | One shared stereo concert room | Room, decay, damping, wet; section sends on secondary focus |
| 08 PERCUSSION | Channel-10 rhythm score | 16 steps, three hit slots per step, preset, subdivision, gate and swing |

The global GLO/MIDI surface remains a platform page, not an ORCH musical page.
The percussion page is a distinct ORCH page and does not replace MIDI/GLO.

## SEQ, ARP and percussion ownership

- SEQ owns the harmonic path and step content.
- ARP owns note traversal: pattern, direction, subdivision, octave span and
  gate. It does not rewrite Tonnetz harmony.
- SEQ and ARP have independent run states and separate pages. They may run
  independently or together on the same musical clock.
- Articulation/ornaments remain a third, separate layer.
- Percussion is a parallel channel-10 rhythm layer. The sequencer owns the
  rhythm; drum-ARP refines subdivisions, gate and swing without transposing
  drum notes. Percussion has its own selected-step cursor.

## Visual treatment

Use the eight 240×124 SVGs as hierarchy references: dark navy/charcoal,
warm ivory type, restrained brass-gold focus and subtle section colors. Each
page has one dominant musical visualization and compact encoder values.
Firmware draws with native LCD primitives; no SVG renderer, photo background,
heap allocation, per-sample UI work or additional FX.

## Portable implementation

The canonical UI implementation consists of:

- `orch_ui.h/.c`: eight-page state, snapshot and bounded encoder edits.
- `orch_ui_input.h/.c`: semantic controls for page/part/lane navigation, explicit
  lane-to-selected-part assignment, independent SEQ/ARP toggles, step navigation,
  percussion hit slots, SPACE focus and encoder detents.
- `orch_ui_led.c`: 16 logical LED intensities in the 0..127 range. HOME maps
  all eight parts to distinct positions; pool diagnostics use separate slots.
- `orch_ui_output.c`: `orch_ui_present()` reads one snapshot and sends that
  same state to the LCD renderer and logical LED callback.

All drawing and LED writes belong in the main/control loop, never in the audio
callback. The output callbacks are platform boundaries; physical mapping
remains outside the portable ORCH modules.

## Integration checklist

- [x] Canonical eight-page snapshot/navigation model.
- [x] Independent SEQ and ARP state/actions.
- [x] Portable percussion page and bounded hit editing.
- [x] Semantic UI input dispatcher, part/lane navigation and explicit lane routing.
- [x] 240×124 native renderer callbacks.
- [x] 16-slot logical keyboard LED frame and eight-part HOME mapping.
- [x] Single-snapshot LCD/LED presentation entry point.
- [x] Strict C99 host tests and sanitizer coverage.
- [ ] Bind LCD callbacks to the actual FM1 LCD primitives.
- [ ] Map real physical scan codes, encoders and key LEDs.
- [ ] Connect platform clock and scheduler dispatch.
- [ ] Validate external MIDI and BLE input/output, note-off identity and
      channel-10 percussion.
- [ ] Build ORCH-enabled and legacy target firmware.
- [ ] Measure target RAM, CPU, audio deadline and DMA behavior.
- [ ] Test LCD, LEDs and audio on physical FM1 hardware.

Host tests do not establish a successful FM1 target build or physical hardware
operation. Do not describe the portable branch as flashable firmware until
the remaining target and hardware checks pass.


## Independent lane selection

The four Tonnetz score lanes are now selected independently of the eight
orchestral parts. `ui.selected_lane` is a 0..3 cursor; changing the selected
part no longer silently changes the harmonic lane being edited. Semantic
`LANE_PREVIOUS` and `LANE_NEXT` events are accepted only on TONNETZ/SEQ and
wrap over the four lanes. PART-page range edits and HOME preset range defaults
apply to the explicitly selected lane. The SEQ renderer marks the selected
lane separately from the current step, while all four lane rows remain visible. Each row displays its destination part. On TONNETZ/SEQ, select a lane, select the desired orchestra part with the part navigation controls, then issue `LANE_ASSIGN_SELECTED_PART` to route that lane. Several lanes may share one part; that part's virtual-player pool provides divisi.

This keeps the concepts distinct: an orchestral part is an instrument/player;
a Tonnetz lane is a compositional voice-leading line. Their assignment can be
handled explicitly by the composition/part-routing model rather than hidden
inside a modulo calculation in the UI.


## HOME seat presentation

HOME renders all eight configurable parts as numbered seats in two columns.
The selected part receives a gold edit marker. The renderer does not infer a
fixed instrument name for each configurable part and does not present CC11
expression as a voice-activity meter. Active voice count and voice steals are
ensemble-level diagnostics shown separately in the header/footer.
