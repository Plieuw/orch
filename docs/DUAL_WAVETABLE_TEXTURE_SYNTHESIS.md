# Dual-wavetable texture synthesis

Status: reusable embedded-audio design note. The ORCH percussion renderer is the reference implementation; this document separates the general pattern from the current ORCH-specific choices.

## 1. Idea

Represent one sound as two independently read layers:
- **Body table**: a short, pitched or resonant waveform. Its phase increment follows the note pitch.
- **Texture table**: a separate noise-like or transient waveform. Its phase has its own increment and is not tied to musical pitch.

The output is the weighted sum of both layers:
```c
sample = body_sample * body_level / 127
       + texture_sample * texture_level / 127;
```

This is useful when an instrument needs a stable resonant centre plus an independently adjustable attack, breath, scrape, rattle or noisy edge. A single shared renderer can cover a family of sounds by changing only a few profile values.

## 2. ORCH reference implementation

| Element | Current ORCH choice |
|---|---|
| Body table | 32 signed 16-bit samples |
| Texture table | 64 signed 16-bit deterministic noise-like samples |
| Body phase | 32-bit accumulator, advanced by the pitch-derived phase increment |
| Texture phase | Separate 32-bit accumulator, advanced by fixed increment `0x6d2b79f5` |
| Table reads | Integer index, no interpolation |
| Texture colour | Coarse table-index offset from `brightness >> 4` |
| Mix controls | `body`, `noise`, `brightness`, each stored as 0–127 |
| Storage | Shared static tables in flash; phase and mix values live per voice |

The table lengths are powers of two. The upper phase bits select an index: `phase >> 27` selects one of 32 body entries; `noise_phase >> 26` selects one of 64 texture entries. The texture offset wraps with `& 63`. The fixed increment is intentionally not a one-entry-per-sample step: the upper six phase bits select the table entry while the full 32-bit accumulator advances, creating a long traversal through table indices. This distinction matters: table length is 64 values, but the generated index sequence is not a simple 64-sample loop.

The texture phase is seeded per note so simultaneous notes do not all begin at the same point in the texture table. The texture phase advances only when the texture level is non-zero. A zero texture level skips both the texture lookup and its phase update.

## 3. Reusable processing pattern

The following is a structural example, not a drop-in replacement. Adapt types, scaling, saturation and phase increments to the target.

```c
static int16_t render_dual_table(voice_t *v)
{
    int32_t y;
    uint32_t body_index = v->body_phase >> BODY_INDEX_SHIFT;

    y = (body_table[body_index] * v->body_level) / 127;

    if (v->texture_level != 0) {
        uint32_t texture_index =
            ((v->texture_phase >> TEXTURE_INDEX_SHIFT)
             + v->texture_offset) & TEXTURE_MASK;

        y += (texture_table[texture_index] * v->texture_level) / 127;
        v->texture_phase += v->texture_phase_increment;
    }

    v->body_phase += v->body_phase_increment;
    return saturate_to_output(y);
}
```

Keep the tables shared and immutable. Keep only the changing state—phase, phase increment and mix controls—in each voice. Avoid allocating tables, generating random numbers, or running a noise filter inside the audio sample loop unless listening tests show that the table method is insufficient.

## 4. Designing profiles

A profile should describe the balance between the two layers, not select a new DSP kernel for every instrument.

| Sound character | Body layer | Texture layer |
|---|---:|---:|
| Clear pitched bar / bell | Strong | Off or very low |
| Drum with defined resonance | Strong | Low to medium |
| Snare-like attack | Medium | Medium to strong |
| Cymbal / tam-tam wash | Low to medium | Strong |
| Soft rattle / tambourine | Low | Medium to strong |

These are starting relationships, not calibrated values. Set actual levels by listening and measuring peak output. Because the two signals can add, test worst-case combinations for clipping and adjust headroom or normalization.

Brightness in the current ORCH version is deliberately inexpensive: it offsets the selected texture-table index. This changes the phase-to-value mapping; it is not a true spectral filter and does not guarantee a monotonic bright-to-dark response. Treat it as a coarse texture variation control until measured and tuned by listening. If a project needs smoother or more predictable colour control, design several precomputed texture tables or a better-indexed texture bank before adding an audio-rate filter.

## 5. Trade-offs and limitations

- **CPU:** two indexed reads and two phase updates when both layers are active; one read and one phase update when texture is disabled. This avoids per-sample PRNG and filter work, but it is not automatically cheaper than every alternative.
- **Flash:** table memory is shared across voices. ORCH currently stores 96 signed 16-bit samples in total (192 bytes, excluding alignment and metadata).
- **Texture sequence period:** the table contains only 64 distinct stored values, but the phase accumulator does not simply step through entries 0, 1, 2 … 63. With the current odd 32-bit increment, the upper-bit index follows a long phase-accumulator traversal; the output is not a simple 64-sample loop. It is still deterministic, uses a limited value set, and is not true white noise. Listen for tonal bias or audible repetition; if needed, compare a longer table or multiple decorrelated tables and measure the flash/CPU cost.
- **Aliasing and pitch:** the body table is a short cycle and can contain strong harmonics. Check the full pitch range for aliasing; a short table is not automatically band-limited.
- **Interpolation:** ORCH uses nearest-index reads to minimize work. This can add stepping or spectral artefacts in other applications. Compare with linear interpolation if the target CPU budget permits.
- **Level:** body and texture can sum beyond the signed output range. Saturation prevents integer overflow at the output but does not replace sensible gain staging.
- **Determinism:** fixed tables and phase increments make the result reproducible. Different per-voice phase seeds decorrelate starts but do not make the texture truly random.

## 6. Porting checklist

1. Choose a resonant/body cycle that suits the sound family.
2. Choose a separate texture table; measure its peak and RMS level.
3. Use power-of-two table lengths if using phase-bit indexing and a bit mask.
4. Give body and texture independent phase accumulators.
5. Derive body phase increment from pitch; choose texture increment for the desired texture repetition rate.
6. Seed texture phase per note or voice to avoid identical starts.
7. Make texture lookup and phase advancement conditional on a non-zero texture level.
8. Keep profile data separate from the shared renderer.
9. Test peak headroom, low/high notes, long decays, repeated notes and simultaneous voices.
10. Listen for tonal bias, cyclic artefacts and aliasing on the actual target hardware; do not assume the table length alone equals the output sequence period.
11. Measure target CPU and flash use; host tests alone do not establish embedded performance.

## 7. ORCH source locations

- Renderer and tables: `firmware/src/orch_engine.c` (`percussion_sample()`).
- Per-voice phase state: `firmware/include/orch_engine.h` (`orch_voice_t`).
- Instrument mix profiles: `firmware/src/orch_instrument_preset.c`.
- Profile and validation overview: `docs/INSTRUMENT_CATALOGUE.md`.

The ORCH host workflow validates compilation and tests. It does not prove sound quality, target-device timing, or hardware compatibility; those require a firmware build for the target and listening/profiling on the FM1.

## 8. Important implementation distinction

A wavetable's **number of stored samples** and the **period of the sequence produced by its phase accumulator** are different properties. With a 32-bit accumulator and an odd increment, the accumulator can traverse its full 32-bit state cycle before repeating. The table still supplies only 64 possible texture values, but the lookup order is determined by the phase increment. When porting this design, document both table length and phase increment; never infer the audible repetition period from table length alone.


## 9. Applying the second lookup to bowed strings

ORCH also applies the pattern to the string family, with a different
relationship between the two tables:

- **Body:** the existing pitch-driven triangle/saw mixture.
- **Contact:** a shared 64-sample asymmetric stick/slip bow-contact cycle,
  indexed from the same pitch phase as the body.
- **CC2:** shifts the contact lookup position and increases its blend, making
  bow energy alter both the contact point and the strength of the contact edge.

Unlike the percussion texture, the bowed contact table is phase-locked to the
note. It is not intended to sound like independent hiss. This gives the second
lookup a role closer to bow friction/contact mechanics than a generic noise
layer. It costs one additional table read and integer mix per bowed voice
sample. All four string presets share this path.

The mapping is a compact creative approximation. It has not yet been
validated by listening on FM1, and its CC2 response should be tuned against
real playing tests. The host test checks that CC2 changes the rendered samples;
it does not establish that the resulting timbre is acoustically convincing.


## Instrument-wide dual scanning

The second table is scanned at a different rate from the pitched body and with a family-specific index permutation. ORCH uses one shared 64-sample excitation contour with independent per-voice scan phase. The family selects the scan relationship: bow contact, air contour, reed edge, lip edge, pluck or harpsichord attack. CC2 shifts the scan point and changes its blend with the body.

This is not a second free-running pitched oscillator. Its scan rate is derived from the played note. It adds one table lookup and one phase update per pitched voice sample, while removing the per-sample PRNG from those paths. Percussion retains its separate deterministic noise-table accumulator. These mappings are first-pass design values and require listening across the instrument ranges.


## 10. Family-specific dual scanning

The pitched ORCH set uses a primary pitch phase plus a second scan phase.
Second-scan contours are shared immutable data for strings, woodwind, brass
and plucked continuo. Flute and reed use different index strides over the
woodwind contour; harp and harpsichord use different strides over the pluck
contour. CC2 offsets the scan and controls its mix. The second phase increment
is calculated at note-on and stored in the existing per-voice state slot,
avoiding repeated increment arithmetic in the sample loop.

The scan ratios retain the existing family relationships: bowed 5/8, flute
5/16, reed 7/8, brass 5/4, harp 7/4 and harpsichord 3/2 of the primary phase
increment. This can create moving partial emphasis and beating without adding
a second oscillator object. These are designed excitation contours, not
physical models. Verify pitch-range aliasing, output headroom and the audible
result on target hardware.


## 11. Articulation-aware second scan

A part-level articulation selector drives the existing second lookup rather
than separate synthesis kernels. Normal uses the family contour; legato slows
scan motion and lengthens release; detache shortens release; marcato raises
scan energy during attack; tremolo adds a shallow phase-derived index offset;
and pizzicato on bowed strings switches to the pluck contour, accelerates the
scan and forces a self-decaying envelope.

The API is orch_engine_set_part_articulation(). A player or sequencer can
change articulation for a part, and active voices on that part receive the
new state. No additional oscillator, filter, LFO or dynamic allocation is
introduced. Validate the audible distinction and target CPU before treating
these as final instrument articulations.


## 12. Sequencer- and ARP-driven scan dynamics

The second lookup now receives musical intent from the same scheduled event
that starts the note. This keeps the audio path small and makes the sequencer,
ARP and instrument model one performance system rather than separate layers.

- **Tonnetz step:** carries velocity, gate and a per-step articulation.
- **ARP pattern:** changes lane order, octave trajectory and gate while
  preserving the parent chord-tone reference and note-off identity.
- **Ornament transformer:** emits pitch alternation for trills and shared
  articulation semantics for legato/tremolo.
- **Engine event adapter:** `orch_engine_apply_event()` converts the event
  into the selected part's instrument voice and applies articulation to that
  note only.
- **Velocity:** establishes amplitude as before, and now also precomputes the
  second-scan rate and contributes a small index displacement. This means a
  soft violin note and a strong violin note do not traverse the same contact
  contour at the same speed. The same principle carries across air, reed, lip
  and pluck contours.
- **CC2:** remains the continuous per-part control and moves the active scan
  point/blend after the initial velocity gesture.

All expensive or stateful decisions are made at note/event time. The sample
loop still performs the existing indexed contour lookup and integer mix; it
does not inspect ARP mode, Tonnetz step, event source, or pattern position.
The scan increment is precomputed once for each voice. Event articulation is
stored per voice so an ornament on one ARP note cannot unexpectedly change
the articulation of other overlapping notes in the same part.

The up/down ARP now advances octave after a full up-and-back traversal.
Rotating ARP changes its starting chord lane each cycle and can rise through
the configured octave span. These are control-rate changes only and do not
increase the per-sample DSP cost.

Host tests verify event propagation, per-note articulation, velocity-dependent
scan increments, ARP rotation/up-down order and note ownership. They do not
establish that the contours sound convincing or that the target FM1 has enough
CPU headroom; those still require hardware build, listening and profiling.
