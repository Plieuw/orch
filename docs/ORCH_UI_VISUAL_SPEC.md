# ORCH UI visual specification

Status: six screen-level SVG mockups and visual hierarchy proposal. These are design previews, not screenshots from running FM1 firmware and not yet wired to the LCD renderer.

## Visual target

Design for the actual 240 × 124 content canvas. The reference direction is a compact orchestral instrument: dark concert-hall blue/charcoal, warm ivory type, restrained brass-gold focus, and subtle section colors. Avoid photographic backgrounds on the actual device: they consume contrast and pixel budget. Concert-hall imagery belongs in concept artwork; firmware uses economical lines, silhouettes, arcs and meters.

## Six screen previews

- [HOME](ui/orch-home.svg) — four orchestral parts, preset identity, voice activity and pool pressure.
- [PART](ui/orch-part.svg) — stage position plus playable register.
- [ENVELOPE](ui/orch-envelope.svg) — ADSR contour and four readable values.
- [PERFORMANCE](ui/orch-performance.svg) — phrase arc, independent CC11 and profile-aware CC2.
- [TONNETZ](ui/orch-tonnetz.svg) — harmonic lattice, P/L/R/HOLD path and four score lanes.
- [SPACE](ui/orch-space.svg) — shared room and four section sends.

## Screen grammar

- Header: ORCH mark, page identity, compact live/platform state.
- Main field: one dominant musical visualization, never a generic grid of knobs.
- Footer: four encoder roles/values in compact form; SELECT secondary action where applicable.
- Selected state: gold outline/marker plus text; section color is supplemental, never the only cue.
- Motion: event-driven cues only (downbeat, note onset, phrase swell, voice activity, reverb tail). Idle screens remain still.

## Page-specific rules

- HOME: fixed Bass, Cello, Viola, Violin rows; preset label, register/level cue and per-part voice count. Total pool use and steals are small footer diagnostics. Never imply an unverified 64-voice pool.
- PART: simplified top-down stage map and playable-range strip derived from the selected instrument profile.
- ENVELOPE: one ADSR contour with four markers; times in ms/s and sustain in percent.
- PERFORMANCE: phrase arc; CC11 and CC2 remain independent. CC2 label follows family: bow energy, breath, brass pressure or percussion energy.
- TONNETZ: lattice and P/L/R/HOLD path above four bass/tenor/alto/soprano score lanes. SEQ and ARP are focus modes on the same page; ARP changes ordering/timing, not harmony.
- SPACE: one room outline and shared stereo tail; four section sends without four separate reverbs.
- GLO/MIDI: channel 10 is labeled ORCH DRUM KIT; show the current mapped kit-piece name or a compact key map. Do not add a seventh ORCH page or display percussion as extra melodic parts.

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

## MIDI channel-10 drum kit

The channel-10 drum kit is a grouped instrument surface on the existing GLO/MIDI platform page. The four HOME rows remain the four orchestral melodic parts. Drum notes use the key map in [INSTRUMENT_CATALOGUE.md](INSTRUMENT_CATALOGUE.md), with ORCH extension keys 82–86 visually separated from the GM1-compatible range. This is a UI contract; the actual FM1 GLO-page renderer still needs to be wired to the engine MIDI adapter.
