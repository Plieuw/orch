# ORCH instrument implementation plan — full orchestra, minimum CPU

**Status:** active implementation specification. The first low-cost string excitation slice is now in the portable engine; it has not yet been target-profiled or validated on an FM1.

**Objective:** a complete, playable orchestra within the FM1 real-time budget. Spend CPU on audible instrument identity, not on running a separate expensive synthesizer for every virtual player.


## 0. Implementation progress

The first implementation slice is present on the `fm1-integration` branch:
- The scheduler now passes each NOTE_ON articulation into the voice renderer.
- The string path uses four shared 32-point spectral tables (violin, viola, cello, contrabass) plus one pluck table; all voices share read-only flash tables.
- The selected string-table pointer is cached at NOTE_ON, so there is no profile switch or table-selection branch in the per-sample string path. The voice stores only a pointer to shared data, not a private table.
- Woodwinds now use shared 32-point flute, piccolo, oboe/reed, bassoon and clarinet excitation tables; preset profile selects the read-only table at NOTE_ON. CC2 scales breath energy and a small noise component without building a separate oscillator per instrument.
- CC2 now also controls sustained-string bow energy through one fixed-point gain in the existing string sample path. Pizzicato intentionally ignores continuous bow pressure: its excitation remains event-driven and decays independently. This adds no filter, oscillator, modulation block or FX.
- Articulation now shapes the onset envelope per pitched instrument profile, not only per family: violin/viola, cello/contrabass, flute/piccolo/reeds, and each brass profile receive bounded integer attack divisors for marcato and staccato. Coefficients are selected once at NOTE_ON and add no state or work to the sample loop; percussion keeps its own transient attack unchanged. Preset routing supplies defaults and event-level articulation can override them. This is a lightweight onset distinction, not a claim of complete bowing/tonguing articulation modelling.
- Brass now uses four shared 32-point horn, trumpet, trombone and tuba spectra. Trumpet also has low-, middle- and high-register spectral variants selected and cached at NOTE_ON, adding register-dependent colour without a branch in the audio sample loop. The profile pointer is cached at NOTE_ON; CC2 scales pressure with one Q15 multiply, and brass no longer advances a noise generator in its sample path.
- Strings and woodwinds now select profile-specific low/middle/high register spectra at NOTE_ON (strings: below MIDI 48 / 48–75 / 76+; winds: below 48 / 48–83 / 84+). Each low/high table is offline-shaped from that instrument's own middle-register spectrum, so violin/cello and flute/oboe identity is retained at the extremes instead of collapsing to a shared family waveform. The voice caches one shared read-only table pointer; the sample loop still performs only the existing 32-point interpolation and has no register/profile branch. The 18 low/high tables add 1,152 bytes of read-only table data while removing four shared 32-point overlays (256 bytes): approximately +896 bytes of flash. The eight brass low/high tables add 512 bytes while replacing two trumpet variants (128 bytes): another +384 bytes. Total added read-only table data is approximately 1,280 bytes, with no per-voice RAM or per-sample DSP increase. Spectral shaping is a first-pass approximation and still needs listening calibration.
- Brass now also selects profile-specific low/middle/high spectra at NOTE_ON: horn, trumpet, trombone and tuba retain their own spectral identity across register changes. The selected pointer is cached in the voice, so the sample loop remains the same bounded interpolation and gain path. The four brass profiles add 512 bytes of low/high table data while replacing the trumpet's former two register tables (128 bytes), approximately +384 bytes of flash and no per-voice RAM or per-sample DSP increase. The generated spectra are first-pass register shaping and require listening calibration.
- Percussion now has a dedicated bounded path: timpani and bass drum use distinct shared pitched 32-point tables; suspended cymbal combines a shared metallic table with the deterministic noise table; concert snare uses the noise table plus a low-cost body component; orchestral triangle uses a compact ring table. No unused wind/brass waveform calculations remain in this path.
- Fixed a renderer defect found during review: the bowed path previously calculated interpolation and then overwrote it with a non-interpolated table sample. Bowed profiles now use the same bounded 8-bit interpolation as pizzicato.
- Pizzicato has its own decaying excitation state; it is not merely the bowed source with a shorter ADSR.
- Attack, decay and sustain targets are prepared at NOTE_ON; sustain lookup and envelope slope division have been removed from the per-sample envelope path. Release slope is calculated once at NOTE_OFF from the current level.
- Host tests cover articulation routing, distinct bowed/plucked output, pluck decay, violin/cello, flute/oboe/bassoon and horn/trumpet, timpani/snare and bass-drum/cymbal/triangle profile output, preset-to-profile mapping and cached table selection. Earlier GitHub Actions run [49670240766](https://github.com/Plieuw/orch/actions/runs/49670240766) passed before the current profile extension; the new commit requires its own CI result.

This is a CPU-oriented first excitation model, not yet a complete realistic string instrument. More detailed legato transitions, dedicated trill/tremolo behavior, section resonances, calibrated instrument spectra and target measurements remain open. No target build or measured CPU claim is implied.

- Preset event gate scaling now uses quotient/remainder arithmetic instead of multiplying a 32-bit duration by a percentage first. This prevents overflow for very long sequence durations, preserves integer-floor behavior, and runs only during event preparation; no audio-loop cost or memory is added. A boundary test covers `UINT32_MAX` durations.

- Wind excitation now has profile-specific breath-noise coefficients (flute/piccolo stronger, reed profiles restrained), resolved and cached at NOTE_ON. The renderer skips noise-table advancement entirely when CC2 breath is zero. Brass profiles now have distinct, bounded monotonic pressure-response curves (trumpet most responsive, tuba least); this is a single integer curve before the existing gain, with no added table, oscillator, filter, per-voice buffer or FX. Both coefficients occupy two bytes per active voice and add only bounded integer arithmetic to the family sample path. Host tests verify all profile coefficients and that closed wind breath does not advance the noise state. These are economical excitation-response refinements, not a claim of full physical modelling; listen and profile on FM1 before calibration.

- Percussion profiles now resolve two transient coefficients at NOTE_ON: noise/modal blend and a one-pole excitation decay. Snare is strongly noise-led, cymbal is metallic/noise-rich, bass drum and timpani retain a body/modal emphasis, and triangle remains nearly tonal. The renderer uses the same shared noise table and existing modal/body source; profiles with no noise contribution skip noise generation. The decay multiplies the existing excitation state, adding one bounded Q15 multiply per percussion sample and one byte of per-voice profile state (the excitation decay uses the existing 16-bit field). No new oscillator, filter, table, buffer, heap use or FX is introduced. Host tests verify all five coefficients and that excitation decays after NOTE_ON. This is a controllable transient distinction, not a fully modelled drum membrane or cymbal; calibrate by listening and measuring on FM1.

- Timpani now has separate low-, middle- and high-register 32-point spectra selected at NOTE_ON (below MIDI 45, MIDI 45–52, and MIDI 53+). The two additional read-only tables cost 128 bytes of flash; no per-voice RAM or per-sample branch is added because the selected table pointer is cached in the voice. This extends the string/wind/brass register-selection strategy to pitched percussion while leaving snare, bass drum, cymbal and triangle untuned. Host tests verify all three pointers are distinct. The spectra are first-pass tonal variants and need listening calibration on the FM1.

## 1. Core decision: one engine, four family renderers

Do not build 30 independent synths. Build one bounded voice renderer with four family engines: strings, woodwinds, brass and percussion. Each instrument preset selects a compact profile inside its family engine. A violin and cello must sound different, but should not require unrelated DSP implementations. Differences come from register, excitation, spectral balance, resonance, articulation and performance response.

A virtual player is a musical identity and controller state, not automatically a continuously-running DSP instance. Only active notes consume per-note audio work. Shared section resources are calculated once per section, not once per player.

The current player layer now also supplies deterministic orchestral seating: four player identities within a part receive small fixed pan offsets around the part's seating position. The offsets are applied at NOTE_ON and recalculated if the part pan changes. This creates a wider, player-resolved section image using the existing pan law; it adds no chorus, delay, pitch shifting, LFO, extra oscillator or other FX. It does not duplicate notes or create additional audio voices. The actual active-note limit remains the engine's 16 render slots.

The current triangle/saw/pulse blend is a temporary test renderer. Remove it from the production path; adding more waveform blends is not an acceptable substitute for instrument models.

## 2. CPU-first architecture

    MIDI / Tonnetz / sequence / ARP
                  |
          bounded event scheduler
                  |
        part + instrument profile
                  |
    conductor and player state (control rate)
                  |
        articulation / excitation
                  |
         active-note allocator
                  |
      STRINGS / WINDS / BRASS / PERCUSSION
                  |
       shared section tone and mix buses
                  |
          ONE shared stereo room
                  |
                output

The audio callback performs only bounded work: dispatch prepared events, render active notes, update inexpensive envelope/interpolation state, accumulate four section buses, process the single shared reverb, saturate and write the output buffer.

The callback must not perform score analysis, range searches, string-based instrument lookup, per-sample random decisions, memory allocation, table generation, UI drawing, logging or blocking synchronization.

### Rate separation

| Work | Rate | Rule |
|---|---|---|
| Score and phrase interpretation | Event or phrase boundary | Never per sample |
| Player and conductor decisions | Initially 100–250 Hz | Update targets only when needed |
| Vibrato, breath and bow controls | Control-rate targets, smoothed in audio loop | No expensive modulation calculation per sample |
| Envelope coefficients | Note event or control block | Precompute increments |
| Pitch and wavetable increment | Note event | No division in sample loop |
| Excitation and resonator | Audio rate only where essential | Fixed, short, bounded operations |
| Section tone/common modulation | Shared per section | Never duplicate for every virtual player |
| Reverb | One shared processor | Never per voice or per part |

These control rates are starting points; verify zippering and CPU on the target.

## 3. Instrument-family models

### 3.1 Strings — first implementation

Profiles: violin, viola, cello, contrabass and pizzicato variants.

**Economy model (default):**
- Band-limited periodic source or compact wavetable as the harmonic foundation.
- Bow excitation represented by a low-cost nonlinear energy/brightness control, not a full friction simulation per sample.
- A small number of shared section resonances shape body colour.
- Per-note state contains pitch phase, amplitude envelope, bow-energy target, articulation and compact vibrato state.
- Pizzicato uses a short pluck excitation and damped modal decay. It is not a bowed patch with a shorter ADSR.

**Optional expressive additions:**
- One short, bounded waveguide/resonator for exposed solo notes only, subject to measured CPU headroom.
- More detailed bow-change and legato transitions.
- Controlled player timing and intonation offsets calculated at event/control rate.

Do not run a long independent string delay line, body convolution or multi-mode physical model for every note in a full ensemble. A full waveguide may be an optional solo quality tier after measurement, not the baseline for all strings.

### 3.2 Woodwinds

Profiles: flute, piccolo, oboe, clarinet and bassoon.

Use two low-cost excitation families:
- **Flute-like:** rounded fundamental, breath-noise component and register-dependent harmonic balance.
- **Reed-like:** compact reed/nonlinear waveshaping table or bounded lookup curve, with profile-specific odd/even harmonic balance.

Shared section tone shaping may provide a small number of resonances. CC2 controls breath energy only for profiles that declare breath support. Tongued attacks are short excitation events; legato is a transition rule, not a second oscillator.

Avoid per-note noise generation when breath/noise amount is zero. Use a shared deterministic noise source with per-note decorrelation only when required.

### 3.3 Brass

Profiles: French horn, trumpet, trombone and tuba.

Use a compact pressure-controlled excitation table:
- Pressure/CC2 controls excitation strength and spectral brightness.
- Register changes harmonic balance.
- Attack profile selects soft, normal or accented onset.
- Legato transition avoids restarting the entire sound when notes connect.
- Profile data sets range, brightness ceiling and section balance.

Do not implement a full lip/bore physical simulation for every active brass note in the first version. Keep one optional richer brass model for solo/foreground use only if profiling proves it affordable.

### 3.4 Percussion

Initial profiles: timpani, concert snare, bass drum, suspended cymbal and orchestral triangle.

- Timpani: pitched modal bank with short mallet excitation and pitch-dependent decay.
- Snare: deterministic noise burst plus a small resonant shell/body component.
- Other percussion: compact transient tables and small modal sets selected by profile.

Percussion is event-driven. Do not spend CPU rendering inactive percussion instruments. Repeated rolls are bounded event trains with a maximum event rate and the shared scheduler.

## 4. Shared DSP resources

Share where musically valid:
- Band-limited wavetable bank, read-only and common to all voices.
- Small excitation/attack tables shared by family.
- Harmonic/resonance coefficient tables, precomputed outside the callback.
- One shared noise generator per family or section, advanced only when needed.
- Section-level resonators/tone shaping, not one full filter bank per virtual player.
- One shared stereo orchestral reverb with four section sends.
- Common tempo, phrase clock and conductor cues.

Per active note, retain only independent state: pitch/phase, envelope, note ID, part/player ownership, articulation, expression target and small transition state. Never share oscillator phase, note envelope or note-off state between simultaneous notes.

## 5. Instrument profile contract

Each profile is data, not a separate DSP branch. Required fields:
- Stable instrument ID and family.
- Playable and preferred register; transposition if applicable.
- Excitation model ID and wavetable/table-bank ID.
- Spectral balance and register curve.
- Attack/release behavior and articulation capability flags.
- CC2 meaning: none, breath, bow energy or pressure.
- Vibrato range/default.
- Section bus and default pan.
- CPU cost tier: economy, standard or solo.
- Optional-model eligibility.

The current 16 presets are only a starting catalogue. Extend the roster through profile data after the four family renderers exist. A preset is not complete merely because it has a name, range and ADSR.

### Articulation is not just ADSR

Keep amplitude envelope as a safety/shaping layer. The sound source must respond to connected legato notes, détaché or tongued re-attack, short/staccato gate, pizzicato/pluck, marcato/accent, and tremolo or measured repeated stroke where supported.

Apply duration/gate modification exactly once in event preparation. Preserve source-event identity and ensure generated NOTE_OFF belongs to the same note instance.

## 6. Voice and ensemble budgeting

The current 16 audio voice slots are a prototype limit, not a proven hardware maximum. The 32 virtual-player allocator is not 32 audio voices.

Do not promise a final voice count before the real FM1 target is profiled. Implement a cost-aware allocator with:
- Per-section minimum reservations where configured.
- A shared pool for remaining active notes.
- Priority based on user-selected part importance and musical role.
- Release-tail recycling before any held note can be interrupted.
- Explicit rejected-note and overload telemetry.
- Predictable reduction of optional model detail under load.

A practical first acceptance target is **eight active parts with simultaneous notes distributed across sections**. The exact simultaneous note count is decided by measured worst-case CPU and RAM. Eight parts does not mean eight notes: parts may be polyphonic, but the active-note budget is finite.

### Graceful quality tiers

| Tier | Use | DSP |
|---|---|---|
| Economy | Dense full-orchestra passages | Wavetable/excitation tables, minimal shared resonances, no optional per-note waveguide |
| Standard | Normal playing | Full family shaping, section tone, normal articulation and player cues |
| Solo | Exposed foreground part | Optional richer model for a small capped number of notes; other parts remain Economy/Standard |

Quality changes must be deterministic and smoothed. The allocator must never change pitch, lose note-off ownership or starve a section to preserve an optional resonance.

## 7. CPU and memory guardrails

The inspected reference configuration uses 44.1 kHz audio, 32-frame render/control blocks and 128-frame DMA halves: approximately 0.73 ms per 32-frame block and 2.90 ms per DMA half at nominal rate. These are platform reference timings, not measured ORCH capacity.

1. Measure worst-case block time, not average CPU.
2. Keep at least 30% of the measured audio deadline unused in the first target build; revise only with real stability data.
3. Protect the existing 64 KiB shared-reverb memory reservation.
4. Avoid per-note delay arrays in default full-ensemble mode.
5. Precompute pitch increments, coefficients and table selections on note events.
6. No floating-point transcendental functions, division, allocation or unbounded loops inside the sample loop.
7. Use fixed-point or bounded integer operations in the hot path unless target profiling proves a specific alternative faster.
8. Do not run two full synthesis engines in parallel as a transition technique.
9. Keep dry audio independent from the shared reverb.
10. Add load telemetry and an overload counter before expanding the roster.

The 30% headroom is a design acceptance target, not a claim that current code meets it. CPU ceiling, voice count, stack use and memory use must be confirmed from an AC79 target build and physical FM1 measurements.

## 8. Implementation sequence

### Phase 1 — Profile contract and hot-path cleanup
- Add profile fields and capability flags.
- Remove unnecessary per-sample noise advancement.
- Move pitch increment, model selection and coefficients out of the sample loop.
- Add per-family CPU counters in host/target diagnostics where available.
- Keep the existing renderer only as a temporary test fallback.

**Exit:** host tests prove deterministic profiles and no unnecessary family work; target profiling baseline recorded.

### Phase 2 — Strings
- Implement shared string-family tables and economy bowed model.
- Implement pizzicato as a distinct excitation and decay path.
- Add register curves and section body colour.
- Add articulation transitions and CC11/CC2 semantics.
- Add A/B audio tests for violin, viola, cello, bass and pizzicato.

**Exit:** family profiles are audibly distinct; full-section stress test passes CPU/RAM limits.

### Phase 3 — Woodwinds and brass
- Implement flute-like and reed-like wind excitation.
- Implement pressure-driven brass excitation.
- Add family-specific attacks, legato and register response.
- Share section tone shaping and table data.

**Exit:** wind/brass profiles have distinct timbre and controllable expression within measured budget.

### Phase 4 — Percussion
- Implement timpani modal model and snare transient/body model.
- Add other instruments using compact event-driven profile tables.
- Bound rolls and dense repeated events.

**Exit:** percussion transients remain clear in a dense ensemble and event queues remain bounded.

### Phase 5 — Full-orchestra mix and adaptive load
- Implement section buses and equal-power seating/pan law.
- Add profile-aware section balance and conductor cues.
- Add economy/standard/solo allocation.
- Validate one shared reverb with all sections active.

**Exit:** full ensemble remains stable, balanced and within worst-case deadline with headroom.

### Phase 6 — FM1 integration and listening
- Wire the portable engine to the HAWK CHUA platform audio boundary only after APIs are reconciled.
- Build the actual AC79 target.
- Inspect linker map, data, bss, pool, stack and DMA buffers.
- Measure 1/2/4/8/12/16 active-note cases where supported, all sections, dense note-offs, long reverb tails and optional solo model.
- Listen on a physical FM1 and revise based on musical evidence.

**Exit:** target build, timing, memory, underrun and physical listening criteria pass. Only then publish a voice-count claim.

## 9. Required tests

**Functional**
- Same-pitch overlapping notes retain independent note IDs.
- Note-off releases only its own note/player.
- All instrument profiles select valid family models and register limits.
- CC11 shapes continuous expression without replacing velocity.
- CC2 affects only profiles that declare its meaning: breath pressure for winds, pressure for brass, and bow energy for sustained strings; pizzicato remains a note-triggered pluck.
- Bowed and pizzicato strings are distinct excitation modes.
- Flute/reed and brass pressure models respond differently.
- Percussion is event-driven and inactive instruments cost no render time.
- Divisi and section routing remain consistent through the shared mixer/reverb.

**DSP**
- Bounded peak level for every model and parameter extreme.
- Stable sustained notes and clean release tails.
- Deterministic output for a fixed event stream and seed.
- No zippering on control-rate changes.
- Anti-aliasing/band-limit tests for wavetable selection across the full pitch range.

**Real-time**
- Worst-case render-block duration and DMA deadline.
- CPU by family, quality tier and active-note count.
- RAM per active note and shared family state.
- Stack high-water marks and linker map.
- Event queue high-water/overflow and rejected-note counters.
- Reverb-only and complete-orchestra CPU cost.
- No underruns during dense full-ensemble passages.

## 10. Explicit non-goals for the first full-orchestra build

- Full finite-element or fluid simulation of every instrument.
- A separate long waveguide or convolution engine per player.
- Sample-library playback as the default architecture.
- Per-instrument insert effects or additional FX layers.
- Autonomous note generation outside the user's Tonnetz/ARP/sequence choices.
- A claimed 32-voice or 32-player audio engine based only on the virtual-player allocator.

**Definition of done:** all orchestra sections can play simultaneously with recognizably different instrument-family behavior, independent note ownership, musical articulation and conductor expression, while worst-case FM1 audio blocks stay within measured deadline and memory budgets. The only FX processor is the single shared stereo orchestral reverb.


- **String dual-table register scanning:** bowed string notes in the low/middle
  and middle/high register overlap zones cache a second pointer to an existing
  profile-specific spectrum at NOTE_ON. The renderer interpolates both tables
  at the same phase and crossfades them with a cached 8-bit weight. This avoids
  abrupt timbre seams while preserving pitch and phase alignment; it is not
  detuning, chorus or another FX layer. Outside the narrow overlap zones the
  secondary pointer is null and the original single-table path is retained.
  Pizzicato remains single-table. No new waveform data is added; the maximum
  added voice state is one pointer plus one byte per active voice (about 80
  bytes for 16 voices on a 32-bit target). Only voices inside the overlap zones
  perform the extra two table reads and interpolation per sample. Host tests
  cover low/mid and mid/high seams, cached weights and pizzicato bypass. This
  first pass needs listening and target-CPU calibration before widening the
  morph zones or extending the method to other families.


## Profile-specific bowed-string pressure response

CC2 remains the shared bow-energy control for sustained strings, but the gain response is no longer identical across the four string sections. Each voice caches a small response coefficient at NOTE_ON (violin 6, viola 4, cello 3, contrabass 2). The bounded curve increases the mid-pressure response most for violin and progressively less for lower sections, preserving a rounder foundation. Pizzicato does not use this curve: its transient remains driven by the event velocity and decaying excitation. This adds one bounded integer curve calculation only on sustained-string samples, no table, oscillator, buffer, heap allocation or FX. The coefficient is cached per voice and does not add state to the conductor or transport. Host tests verify all four cached profile values and the separate pizzicato articulation path; target timing and listening still need validation on FM1.


## Profile-specific woodwind breath response

CC2 drives both the sustained woodwind level and its existing air/reed excitation. Each active voice caches a compact response coefficient at NOTE_ON: flute 1, piccolo 2, oboe 5, clarinet 4 and bassoon 3. The bounded mid-pressure curve is strongest for reed instruments, while flute-family profiles remain closer to a linear air-column response. The same shaped pressure feeds the existing noise colour blend; closed breath still skips noise generation/state advancement. No additional noise source, wavetable, oscillator, filter, buffer, heap allocation, conductor state or FX is introduced. This adds one byte of per-voice profile state and a bounded integer curve calculation on woodwind samples. Host tests verify all coefficients and ensure brass profiles do not inherit wind response. Target CPU and listening validation remain required.


## Conductor downbeat articulation for brass

The shared transport now applies a small preset-specific velocity accent to melodic brass NOTE_ON events when the conductor marks a downbeat: French horn +4%, trumpet +10%, trombone +7%, tuba +3%. The accent is applied after conductor dynamics and the existing four-cell preset phrase shaping, so it reinforces the conductor's bar structure without changing Tonnetz harmony, pitch, event timing, gate, note identity or stored tables. It is event-rate only, saturates at MIDI velocity 127, and never modifies NOTE_OFF or channel-10 percussion. No additional DSP, voice state, wavetable, buffer, heap allocation or FX is added. Host tests cover all four values, saturation and NOTE_OFF preservation. Physical listening remains necessary to tune the accent strengths.
