# ORCH UI visual specification

Status: eight screen-level SVG mockups and visual hierarchy proposal. These are design previews, not screenshots from running FM1 firmware and not yet wired to the LCD renderer.

## Visual target

Design for the actual 240 × 124 content canvas. The reference direction is a compact orchestral instrument: dark concert-hall blue/charcoal, warm ivory type, restrained brass-gold focus, and subtle section colors. Avoid photographic backgrounds on the actual device: they consume contrast and pixel budget. Concert-hall imagery belongs in concept artwork; firmware uses economical lines, silhouettes, arcs and meters.

## Eight screen previews

- [HOME](ui/orch-home.svg) — eight-part orchestra overview, preset identity, voice activity and pool pressure.
- [PART](ui/orch-part.svg) — stage position plus playable register.
- [ENVELOPE](ui/orch-envelope.svg) — ADSR contour and four readable values.
- [PERFORMANCE](ui/orch-performance.svg) — phrase arc, independent CC11 and profile-aware CC2.
- [TONNETZ / SEQ](ui/orch-tonnetz.svg) — harmonic lattice, P/L/R/HOLD path and four score lanes.
- [ARP](ui/orch-arp.svg) — independent traversal, direction, rate and octave span.
- [SPACE](ui/orch-space.svg) — shared room and four section sends.
- [PERCUSSION](ui/orch-percussion.svg) — 16-step pattern, three hit slots and drum subdivisions.

## Screen grammar

- Header: ORCH mark, page identity, compact live/platform state.
- Main field: one dominant musical visualization, never a generic grid of knobs.
- Footer: four encoder roles/values in compact form; SELECT secondary action where applicable.
- Selected state: gold outline/marker plus text; section color is supplemental, never the only cue.
- Motion: event-driven cues only (downbeat, note onset, phrase swell, voice activity, reverb tail). Idle screens remain still.

## Page-specific rules

- HOME: eight clearly numbered part seats in two columns. The selected part is marked explicitly; total active voices and steals remain separate ensemble diagnostics. Do not display expression as a per-part voice meter or invent fixed instrument names for configurable seats. Never imply an unverified 64-voice pool.
- PART: simplified top-down stage map and playable-range strip derived from the selected instrument profile.
- ENVELOPE: one ADSR contour with four markers; times in ms/s and sustain in percent.
- PERFORMANCE: phrase arc and live conductor timbre (CC74); CC11, CC2 and CC74 remain independent. CC2 label follows family: bow energy, breath, brass pressure or percussion energy.
- TONNETZ / SEQ: lattice and P/L/R/HOLD path above four bass/tenor/alto/soprano score lanes. ARP is a separate page and changes traversal/timing, not harmony.
- ARP: show traversal, direction, rate, octave span and gate independently from SEQ run state.
- PERCUSSION: show a 16-step rhythm strip, three hit slots per step and the independent drum subdivision/gate/swing controls; never transpose channel-10 hits.
- SPACE: one room outline and shared stereo tail; four section sends without four separate reverbs.

## Implementation constraints

1. Draw only in the main/control loop, never in the audio callback.
2. Use existing LCD primitives and bounded loops; no heap allocation or per-frame particle effects.
3. Keep four encoder jobs visible and stable on every page.
4. Read engine state through public getters and allocator stats; write only through public control APIs.
5. Compile the ORCH renderer only behind the confirmed ORCH build guard. Preserve legacy HAWK CHUA rendering and preset semantics when ORCH is disabled.
6. Treat SVGs as geometry and hierarchy references. Recreate them with native pixel primitives and fonts available in firmware; do not ship an SVG renderer or photographic textures on the FM1.
7. Verify text fit, flicker, frame time, DMA interaction and legacy-page regression on target hardware before release.

## Integration status

The HAWK CHUA branch's existing ui.c is still the legacy CHUA interface and the simple ORCH contract explicitly records that ORCH is not wired yet. These previews make the visual direction concrete; they do not claim firmware integration or hardware validation.