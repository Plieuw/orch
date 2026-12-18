# ORCH scope (December 2026 redefinition)

This replaces the scattered milestone lists as the statement of what ORCH is and is not.
It restates the original goal (README, `ORCH_IDENTITY.md`) and turns it into decisions the
code follows.

## The original goal, restated

ORCH is a **human-directed virtual orchestra** for the M-VAVE FM-1. The musician is
composer and conductor: they supply harmony, lines and intent. ORCH supplies players that
*perform* that material as an ensemble: section balance, phrasing, dynamics, articulation,
register, a shared hall. It does not compose on its own and it is **not HAWK CHUA with
orchestral presets**.

## What changed in this redefinition

1. **ORCH is its own firmware.** The FM-1 image built with `FELUCCA_ORCH=1` contains the
   Felucca platform (boot, safety nets, audio DMA, keys/encoders/LEDs, LCD primitives and
   fonts, USB/TRS MIDI, flash store, update entry) and ORCH. HAWK CHUA's synth, keyboard
   logic, KARMA, ARP, UI, presets and remote editor are not compiled in. ORCH owns its main
   loop, its input, its clock, its pages and its saved scene.
2. **One musical clock, three layers with one relationship.**
   - **SEQ = harmony.** The Tonnetz path is the chord progression. Each SEQ step is one
     chord, voiced over four lanes, and each lane is *held* by its orchestra part for the
     step (the harmonic bed). The chord length is a musical value (default a half note).
   - **ARP = figuration of that harmony.** The ARP never replaces the harmony and never
     scatters notes over the lane parts. It is one more player, on its own part (default the
     harp), that walks through the *current* chord: the SEQ chord when SEQ runs, otherwise
     the chord held on the keys. It runs at its own rate on the same clock and picks up a
     chord change at its next step. Its notes are folded into its instrument's register.
   - **Percussion = the grid.** The percussion table is 16 sixteenth notes (one bar), on the
     same clock, independent of the chord length. Subdivision gives rolls.
   - The keyboard always sets the key: holding a chord while SEQ runs re-roots the path at
     the next step (the musician conducts the harmony, the path does the voice-leading).
   - Tempo: MIDI clock when it runs, otherwise the internal BPM (SEQ page).
3. **Better sound sources.** String, woodwind and brass wavetables are generated from a
   documented source–filter model (harmonic source slope × instrument formants), separately
   per register and band-limited for that register, so high notes do not alias and low
   notes keep their body. A delayed, family-specific vibrato (mod wheel adds depth) is the
   performance layer the identity document asked for.
4. **A calm screen.** The UI redraws only what changed, in fixed regions, at a bounded frame
   rate; no full-screen clears after boot.

## In scope for the FM-1 beta

- 8 parts, 34 instruments (strings, winds, brass, tuned and untuned percussion, harp,
  harpsichord, orchestral kit), 16 voices, shared stereo hall.
- Live playing of the selected part from keys and MIDI (velocity, CC 1/2/7/10/11/64/74/91,
  program change, channel 10 kit), octave buttons.
- SEQ (8-step Tonnetz path, editable), ARP (pattern, rate, octaves, gate, its own part),
  percussion table (5 patterns, editable steps).
- Conductor phrasing and section expression.
- Scene save/load to flash (SAVE).
- Host tests that play the whole firmware path; CI target build.

## Out of scope for this beta (later)

- BLE MIDI (exists on the HAWK CHUA BLE branch; port after the standalone build is proven).
- Physical string/bow models (`STRING_MODEL_PORT_PLAN.md`), per-player humanisation of
  timing, phrase-length paths with variation.
- Multiple scenes, scene morphing.

## Not ORCH

- Autonomous composition, reharmonisation or melody generation.
- A 128-parameter synth surface.
- Per-voice effect chains.

## Hardware truth

Nothing above is "done" until it has run on an FM-1: start-up, RAM, CPU per audio block,
voice count and sound. Host tests and a successful CI build are reported as exactly that.
