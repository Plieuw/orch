# Canonical ORCH UI port and page model

**Canonical repository:** `Plieuw/orch`  
**Integration base:** `fm1-integration`  
**Working branch:** `integration/orch-canonical-ui`

This document supersedes older six-page wording where it conflicts with the user's explicit requirement that SEQ and ARP have separate pages and separate controls.

## Repository consolidation decision

- The portable orchestra engine, scheduler, conductor/performance model, Tonnetz, ARP pattern engine, ornament transformer, shared reverb, tests and UI model remain in `Plieuw/orch`.
- The HAWK CHUA repository is not an ORCH source-of-truth. It is only a possible later platform adapter location for the LCD, buttons, encoders, MIDI and BLE hardware interfaces.
- Do not copy its `orch_ui.c` renderer directly. It depends on a different conductor/sequence API and accesses HAWK-side state. Its page artwork, interaction findings and control intent can be adapted here, but the canonical engine API must remain authoritative.
- The previous `feature/full-instrument-catalogue` UI renderer also reads fields directly from a different conductor/engine structure. It is a useful visual prototype, not a compatible implementation to paste into `fm1-integration`.

## Canonical page map — seven screens

The original six-panel reference remains the visual authority. ARP is an additional dedicated operating page because SEQ and ARP have independent jobs and independent controls. They share the same musical material and clock; neither is a sub-mode that hides the other.

| Page | Purpose | Primary controls |
|---|---|---|
| 01 HOME | Conductor overview, four principal orchestral seats, preset and voice activity | Section/part, preset, mute/enable, status |
| 02 PART | Selected instrument, playable range, stage placement and divisi | Player, register/range, section/pan, divisi |
| 03 ENVELOPE | Instrument-profile response | Attack, decay, sustain, release |
| 04 PERFORMANCE | Expression and instrument-aware excitation/articulation | CC11, CC2, articulation, realism/phrase |
| 05 TONNETZ / SEQ | Harmonic path and sequence | Root/mode, P/L/R/HOLD transform, step, velocity/gate |
| 06 ARP | Independent pattern traversal over the current Tonnetz/SEQ note material | Pattern, direction, rate/subdivision, octave span/gate |
| 07 SPACE | One shared stereo concert hall | Width, decay, damping, wet; section sends on secondary focus |

The existing GLO/MIDI surface remains a platform page, not an ORCH musical page. Channel-10 percussion remains on the existing MIDI/GLO route and shares the sequence clock where enabled.

## SEQ and ARP relationship

- SEQ owns the harmonic path and step content. It decides which Tonnetz harmony is active at each step and carries lane, velocity/accent and gate information.
- ARP owns note traversal. It selects the order, subdivision, octave span and gate of notes supplied by the active Tonnetz/SEQ material.
- Both can run together. ARP must not rewrite the Tonnetz path, and changing ARP parameters must not start/stop SEQ as a side effect.
- The articulation/ornament transformer is a third, separate layer. It may add family-appropriate legato, trill, turn or tremolo behavior when enabled; it is not the ARP pattern engine.
- Drum/percussion patterns remain coordinated with the shared musical clock and do not replace the melodic ARP.

## Visual treatment

Keep the supplied six-panel composition: dark lacquer navy/charcoal, narrow title strip, lyre/page identity, fine gold rules, warm ivory serif labels, restrained section colors, one dominant musical visualization and compact encoder values. The dedicated ARP screen reuses the Tonnetz lane visual language but emphasizes traversal order, direction, subdivision, octave span and gate. It must not look like a generic synth control page.

The seven-screen web gallery is a design preview, not a live device connection. Firmware rendering must use native LCD primitives and remain legible at 240×124. No SVG renderer, photo background, heap allocation, per-sample UI work or additional FX.

## Implementation boundary

The canonical UI code must not inspect engine internals. It reads a stable snapshot through public getters and writes through public setters from the main/control loop. Missing getters/setters must be added to the canonical engine and covered by host tests before a control is shown as active. Do not display fake values or interactive controls that do nothing.

The renderer is portable and knows only the snapshot plus display callbacks. The FM1 adapter owns actual LCD primitives, physical key scan codes, encoder detents, LED output, MIDI transport and BLE. MIDI and BLE transport must remain available when the ORCH UI is active.

## Integration checklist

- [x] Establish `fm1-integration` as the canonical portable engine base.
- [x] Bring the six reference SVGs and the gallery into this canonical repository.
- [x] Add a distinct ARP screen concept and gallery entry.
- [x] Record the seven-page contract and independent SEQ/ARP ownership.
- [x] Implement canonical seven-page snapshot/navigation model with bounded encoder actions.
- [x] Add public per-part ADSR, pan, family, CC11/CC2 and diagnostics readback APIs.
- [x] Add host tests for page navigation, encoder mapping, live Tonnetz root changes, independent SEQ/ARP parameter state, SPACE room/sends and renderer bounds.
- [x] Add portable 240×124 native renderer callbacks for all seven pages.
- [ ] Validate MIDI and BLE input/output, LEDs, button scan codes, LCD bounds and encoder scaling on hardware.
- [ ] Build target firmware and measure RAM, CPU and timing.

Host tests on the portable engine do not establish a successful FM1 target build or physical hardware operation.

## Current implementation result

The canonical model and renderer now live in `firmware/include/orch_ui.h` and `firmware/src/orch_ui.c`. The renderer uses only three small LCD primitives (filled rectangle, line and text) and fixed 240×124 coordinates; it allocates no memory and does no audio-rate work. Its data comes from a snapshot. The model's controls are bounded and update the live Tonnetz state for root changes, not just the configuration copy. SPACE SELECT switches between the shared-room controls and the four section sends.

The host suite is green on commit `de7e3e86ac905cd4d3994148b9774a833dbe645c`, including the seven-page UI model/render bounds test and sanitizers. This is still not an FM1 target integration: the LCD primitive bindings, actual page-button scan codes, encoder detents, LED behavior, and PLAY/SEQ/ARP scheduler transport remain to be wired and verified on hardware. MIDI and BLE transports have not been changed by this portable UI work.
