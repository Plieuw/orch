# ORCH UI visual specification

Status: six-page visual contract for the FM1 renderer. The uploaded concert-console reference defines the desktop composition; the firmware adapts its hierarchy to one 240 × 124 page at a time.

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


## Concert-console reference and unified conductor model

The 2026-12-16 six-panel reference is the visual authority for the overall
composition: a dark concert-hall surface, fine warm-gold frames, a lyre/page
identity, restrained orchestral section colours and one dominant musical
visual per page. Its six panels map directly to the six ORCH pages above.
The desktop image is not copied literally onto the FM1 LCD; the six panels
become six navigable scenes using the existing physical page buttons.

The UI must now represent the unified conductor model rather than a collection
of independent instrument widgets:

- **HOME / Conductor:** four principal orchestral seats remain visible
  (Bass, Cello, Viola, Violin). Each seat summarizes its current preset,
  register, player activity and section colour. Total active voices, steals,
  and dropped events are secondary orchestra-wide telemetry. Where the
  conductor has more virtual players than principal seats, the UI exposes
  those players through the selected PART/section focus; it must not squeeze
  every virtual player into the HOME list.
- **PART / Players and sections:** selecting a principal seat reveals its
  assigned preset, family, playable range, player enable state, section
  expression and divisi state. Divisi display must reflect actual note routing
  and preset ranges; it must not suggest that the UI creates extra voices.
- **ENVELOPE / Instrument response:** the selected player's actual profile
  envelope is shown. ADSR remains instrument-specific; a one-shot percussion
  profile is not presented as a sustained bowed envelope.
- **PERFORMANCE / Conductor:** the phrase arc is accompanied by the current
  phrase role (Opening, Continuation, Response, Climax, Close), bounded
  tension, previous-phrase memory and transition (Rest, Release, Carry,
  Turn, Answer). CC11 and profile-aware CC2 remain distinct. The visualizer
  reads conductor state; it does not infer a cadence from the graphic.
- **TONNETZ / Score:** the four bass/tenor/alto/soprano lanes remain the
  composition source. The UI shows the existing path, lane assignment,
  sequence step, velocity and gate; ARP focus shows traversal/subdivision
  without changing the harmony.
- **SPACE / Shared hall:** one stereo room, section placement/sends and one
  shared tail. It is not a per-player effect rack and must not imply additional
  effects beyond the shared reverb.

### UI data boundary

The display reads a stable, read-only status snapshot from the conductor.
It must not inspect or mutate engine internals from renderer code. The snapshot
contains per-player family/preset/enabled state, active note and voice counts,
player and section expression, divisi state, phrase role/transition/tension,
measure position, voice steals and dropped-event count. UI controls continue
to call public setters from the main/control loop only.

Phrase labels and transition cues are explanatory telemetry, not score truth.
Without explicit score/cadence metadata, the display should call them
"conductor interpretation" or use concise state names; never claim that a
heuristic has proved a cadence. If phrasing is bypassed, show that state
explicitly and restore neutral expression display.

### Visual adaptation rules

- The image's rich photographic orchestra and full-page panels are concept
  art only. On the FM1, retain the gold frame, lyre mark, section colours,
  stage/score/room motifs and numeric hierarchy using native primitives.
- A single page is displayed at once. The existing PAGE/EDIT/ENV/LFO/SEQ/ARP/FX
  buttons keep their established routing; SEQ and ARP remain two focuses of
  TONNETZ, not a seventh and eighth page.
- Four encoder roles and their current values remain visible. A control that
  has no public setter/getter is marked unavailable or omitted; never show a
  decorative slider that appears interactive but does nothing.
- Home seat count is four principal orchestral parts, not a claim that the
  complete conductor only has four virtual players.
- No new audio processing, framebuffer, heap allocation, per-sample UI work
  or additional FX is introduced by this model.


## 2026-12-16 visual refinement — impression of the supplied six-panel reference

The supplied image is the composition and atmosphere reference, not merely a
palette reference. The screen studies have therefore been redrawn to preserve
its key visual grammar:

- the same three-column / two-row family of six screens;
- narrow black-blue title bars with lyre mark, page number and serif title;
- warm gold fine frames and subtle inner borders;
- a large orchestral scene or musical visual in the upper half;
- compact, legible controls in the lower half;
- restrained section colours: muted red, amber, teal and parchment;
- concert-hall architecture, stage lighting, orchestra silhouettes and
  overhead ensemble geometry as recurring visual motifs.

The new SVGs deliberately use illustrated stage impressions and layered
lighting rather than literal photographic assets. This keeps them lightweight,
scalable and reproducible while retaining the visual character of the supplied
reference. The gallery presents all six scenes together in the original
three-by-two arrangement. Each is a composition study; the 240 × 124 target
still requires simplification and typography fitting during the native LCD
renderer stage.

The screen-specific imagery follows the actual ORCH structure: HOME is the
conductor with four principal sections; PART shows the ensemble and register
keyboard; ENVELOPE uses an instrument response curve; PERFORMANCE places the
phrase arc over the concert stage; TONNETZ combines the harmonic route with
the four score lanes; SPACE depicts one shared concert hall and its section
sends. The visual treatment must never imply extra DSP voices or effects.


## Complete page identity and encoder language

The six scenes use a stable page identity and four fixed encoder roles. The
roles are a UI contract for the control-loop integration; they are labels, not
claims that every parameter is already connected to a setter.

| Page | Encoder 1 | Encoder 2 | Encoder 3 | Encoder 4 |
|---|---|---|---|---|
| HOME | Section | Player | Voices | Preset |
| PART | Player | Register | Divisi | Enable |
| ENVELOPE | Attack | Decay | Sustain | Release |
| PERFORMANCE | Expression | Excitation | Phrase | Memory |
| TONNETZ / SEQ | Root | Transform | Step | Gate |
| TONNETZ / ARP | Pattern | Direction | Rate | Gate |
| SPACE | Width | Decay | Damping | Wet |

The C UI model exposes these page identities through
`orch_ui_get_page_info()`. The ARP focus has its own encoder labels while
remaining inside TONNETZ. This keeps the physical page count at six and avoids
a misleading extra ARP screen.

### Complete screen impression / gallery

The gallery at `docs/ui/index.html` presents the six panels together in the
reference's three-column / two-row composition. Each panel opens a larger
inspection view with its purpose and encoder vocabulary; keyboard left/right
navigation works while the inspection view is open. The gallery is a design
preview, not a live FM1 connection or a substitute for the native LCD renderer.

The control vocabulary must be wired only where the corresponding public
control API exists. Until then, the role remains a design contract and must not
be drawn as a functioning slider or encoder value. The renderer remains
main-loop-only and must preserve the existing CHUA UI when ORCH mode is off.


## Authoritative composition correction — match the supplied six-panel artwork

The supplied six-panel image is the authoritative visual reference. The prior
wide 480 × 248 SVG studies are not an acceptable final interpretation: they
compress the page vertically and turn the rich square instrument panels into
generic landscape widgets. Do not use that composition as the target.

### Shared geometry and visual language

- Each page is a near-square panel, matching the reference's roughly 1:1 cards.
- Keep the lyre emblem, two-digit page number, large serif page title and a
  small page-specific pictogram in the narrow top bar.
- Directly beneath the title bar, give the page a large, immersive visual:
  conductor and hall, overhead orchestra, envelope graph, stage/phrase arc,
  Tonnetz network, or concert-hall space image.
- Put the functional controls in the lower part of the panel, not in detached
  generic cards. Use the same dark lacquer surface, thin warm-gold rules,
  ivory serif labels, gold numeric values and restrained family colours.
- Use subtle borders, engraved divider lines and ornamental footer flourishes.
  Avoid modern dashboard chrome, bright gradients, pill buttons and unnecessary
  labels.
- Preserve the supplied image's hierarchy, density and generous typography.
  New content should look engraved into the instrument panel.

### Page composition and musical content

1. HOME: large rear-view conductor in the concert hall. Beneath it, four
   compact section rows (Bass, Cello, Viola, Violin), each with family colour,
   orchestral instrument name, practical register, activity/voice indication
   and a small level/participation trace. Bottom strip: active voice count,
   orchestra preset and settings symbol. This is the orchestra overview, not
   an all-parameters page.

2. PART: overhead ensemble image as the dominant visual. A restrained title
   identifies the selected family and instrument (for example Strings —
   Violins). The bottom keyboard/register strip is central: visible range,
   active register and a clear selected-range marker. Player/divisi selection
   is represented by the stage/seat focus and compact labels, not a long list.

3. ENVELOPE: a large, clean ADSR curve with four visible control points and
   subtle grid. The lower band gives Attack, Decay, Sustain and Release as
   four equal columns with values and units. Keep the expressive contour
   prominent. Instrument profile may change the contour and labels where a
   one-shot or plucked instrument does not use a conventional sustain.

4. PERFORMANCE: orchestral stage image with the phrase/expression arc as the
   main visual. Below it, two side-by-side controls for CC11 Expression and
   CC2 Excitation with bars and numeric values. The bottom is split between
   articulation (e.g. Legato) and realism/playing character. Phrase role and
   transition memory can appear as subtle secondary cues, never replacing
   the two primary performance controls.

5. TONNETZ: preserve the reference's split composition: four coloured voice
   labels at left, harmonic Tonnetz path in the centre, and P/L/R/HOLD
   transform controls at right. The lower area is a compact musical staff /
   step display with velocity and gate. For ARP, use the same page identity
   and replace the lower step/staff region with an ARP pattern/traversal strip
   and subdivision/gate controls. Do not add a seventh page. Keep sequence
   and ARP visually related but distinct enough to prevent accidental edits.

6. SPACE: concert hall image with a visible stereo-space canopy/field. Beneath
   it, a single stereo-width slider. The lower control line shows shared Room
   Decay, Damping and Wet values, followed by four small section send indicators
   for Strings, Winds, Brass and Percussion. This is one shared reverb stage,
   not per-section reverb instances or an added FX rack.

### Interaction principles

- The image's compact visual controls are readouts of actual ORCH state.
  Never invent static values such as 78% or 3.8 s as if they were live state.
- Keep page changes on the existing six-page navigation.
- Encoder focus should follow the selected visual region. On TONNETZ only,
  a deliberate focus action switches between sequence and ARP control sets.
- The four encoder roles are contextual. They must match the visible region
  and never imply an unsupported parameter.
- Preserve the existing CHUA UI when ORCH mode is disabled.
- The FM1's small physical display requires a faithful reduction of each
  composition, not a redesigned landscape dashboard. If a detailed region
  cannot remain legible, simplify its contents while retaining its visual
  hierarchy and musical meaning.
