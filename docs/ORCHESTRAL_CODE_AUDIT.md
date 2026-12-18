# ORCH whole-code orchestral implementation audit

**Audit target:** `fm1-integration` at `dda2d462503f88d8079b39763d469f8e19838c31`  
**Purpose:** compare every current portable source module and governing document with the original product definition: a playable, human-directed virtual orchestra for FM1.

## Executive finding

The repository now has bounded, profile-selected excitation paths for strings, woodwinds, brass and percussion, alongside the musical-control foundation. These are economical first-stage instrument models, not yet a validated, realistic full orchestral renderer: register-dependent anti-aliasing, expressive articulation transitions, section resonances, target profiling and physical listening remain open.

The next development phase must be an orchestral-engine redesign, not a synth parameter expansion. Keep the platform shell, canonical event lifecycle and human-directed musical tools. Replace the generic voice renderer and reorganize ownership around instrument, player, section and divisi.

## 1. Code-level findings

### Critical — family excitation is present, but still an economical first stage

File: `firmware/src/orch_engine.c`, function `voice_sample()`.

- Strings, winds and brass now select shared read-only profile tables at NOTE_ON; pizzicato has a separate decaying excitation.
- Wind profiles use a shared deterministic noise component for breath; brass pressure uses CC2; percussion has separate table/noise paths for timpani, snare, bass drum, suspended cymbal and triangle.
- The family paths are bounded and avoid per-note table copies, but the tables are compact single-cycle/excitation shapes rather than complete acoustic instrument models.
- Register-dependent anti-aliasing, bow/reed/lip transition behavior, richer body resonances and target-calibrated spectra are not yet implemented.
- The generic triangle helper remains only in the percussion snare/body fallback, not as the common source for all families.

**Decision:** continue improving the existing family excitation architecture. Do not reintroduce a general synth waveform blend or add per-instrument expensive DSP chains. Add register-aware spectral selection and instrument articulation only where it provides audible value within measured CPU limits.

### Critical — voice and part ownership are not yet orchestral

Files: `orch_engine.h/.c`.

- The engine has 16 generic voice slots and 8 part IDs, but no explicit instrument instance, player identity, section roster, divisi group or allocation policy per part.
- Voice stealing is global oldest-release/oldest-active. A busy part can consume slots needed by another section.
- The engine changes a part's family and ADSR when a note arrives with a different family. This makes family identity mutable at note time rather than an invariant of an assigned instrument.
- There is no distinction between a written part, a divisi subdivision and an individual virtual player.
- The 16-slot count is a prototype cap, not a measured FM1 polyphony target.

**Decision:** add a stable orchestra configuration: part → instrument definition → section → player pool. Allocate notes within each part/section first, then apply a documented global fallback policy. Keep note IDs and source-event traceability through divisi. Polyphony must be measured, not inferred from the current array size.

### High — envelopes are generic amplitude gates, not complete performance behavior

Files: `orch_engine.c`, `orch_engine.h`, `orch_instrument_preset.c`.

- One ADSR controls all families and instruments. Preset differences mostly change ADSR values.
- The same envelope is used for bow sustain, breath sustain, brass sustain and percussion decay.
- Note transitions do not currently invoke instrument-specific legato, bow change, tonguing, breath re-attack, brass articulation or percussion stroke behavior.
- Preset articulation currently modifies event duration by a gate percentage. This is a useful short-note mechanism, but it is not a full articulation engine and must not shorten durations twice in both preset preparation and scheduler logic.
- The current preset list is a partial instrument catalogue, not a full orchestral roster.

**Decision:** preserve ADSR as an optional amplitude contour, but make articulation state and excitation behavior primary. Each instrument profile defines supported articulations, transition rules, dynamic response and register behavior. Separate note gate from acoustic release/tail.

### High — conductor currently shapes a simple phrase arc

Files: `orch_conductor.c`, `orch_performance.c`.

- The conductor computes a deterministic phrase arc and section CC11 values.
- It scales note-on velocity by phrase dynamics. This conflates initial attack energy with continuous phrase expression.
- It does not yet coordinate player breathing/bowing, section attack/release cohesion, articulation, phrase hand-off or ensemble balance.
- The section-to-part map is configurable in performance state, but the audio engine's reverb send grouping is hard-coded separately.

**Decision:** retain the deterministic conductor foundation. Separate attack velocity from continuous expression. Produce bounded performance cues for section dynamics, attack/release shaping, bow/breath energy, vibrato and articulation. Make the audio mix and reverb consume the same canonical section assignment.

### High — reverb section routing has inconsistent ownership

Files: `orch_engine.c`, `orch_engine.h`, `orch_performance.c`, `orch_reverb.c`.

- The engine currently maps reverb sends with `part >> 1`.
- The performance module separately maps parts 0–1, 2–3, 4–5 and 6–7 to four sections by default.
- The engine header describes those same pairs as bass/cello/viola/violin, while performance defaults describe them as strings/woodwinds/brass/percussion.
- These two meanings cannot both be correct. A custom `orch_performance_set_part_section()` does not update the renderer's hard-coded reverb grouping.

**Decision:** one authoritative section assignment must be stored in the orchestra configuration and used by conductor, section mixer, voice allocator, UI and reverb sends. Use section names consistently. Do not let the reverb infer section identity from a part number.

### Medium — panning and mix are prototype quality

File: `orch_engine.c`.

- Pan uses a linear left/right split rather than a documented equal-power or orchestral seating law.
- Voices are summed directly to stereo; there is no explicit section bus gain/headroom stage or orchestral balance model.
- Wet and dry are added directly; saturation is only applied at final output.
- There is no measured headroom strategy for dense chords and full-ensemble passages.

**Decision:** introduce fixed-point section buses with defined headroom, section balance, seating/pan law and a single master output. Preserve a continuously available dry path. Measure worst-case clipping and CPU.

### Medium — musical event tools are useful but need orchestral integration

Files: `orch_scheduler.c`, `orch_tonnetz.c`, `orch_arp_pattern.c`, `orch_arp.c`, `orch_instrument_preset.c`.

- The bounded scheduler and note IDs are a sound foundation for deterministic event ownership.
- Tonnetz P/L/R/HOLD and four role-aware registers are composition/voicing tools, not an orchestration or sound engine.
- The separate ARP pattern and ornament transformer is the correct conceptual separation; however, ornament behavior is currently limited to basic trill/tremolo-like segmentation and family capability flags.
- Preset ranges and roles are useful metadata but are not yet linked to a complete instrument roster, player model or allocator.
- The pipeline needs one explicit contract for event preparation order so duration, articulation, conductor cues and note-off generation cannot be applied twice.

**Decision:** retain Tonnetz as a user-directed harmonic source. Keep ARP pattern distinct from instrument articulation. Route live MIDI, sequence, Tonnetz and ARP through the same scheduler, orchestration, player-performance and instrument-rendering pipeline.

### Medium — shared reverb is the only FX layer

Files: `orch_reverb.c`, `orch_space_control.c`.

- The shared stereo reverb and section sends fit the product definition.
- The reverb is a master orchestral space processor, not an instrument insert or synth FX rack.
- The SPACE controller is only a portable control contract; it is not wired to the FM1 physical controls yet.
- Do not add per-voice FX, per-part FX chains, chorus/delay racks or a general-purpose FX page.

**Decision:** keep one central reverb as the only FX layer. All other tone shaping belongs inside instrument models or section acoustics, not a general FX bus.

## 2. Module disposition

| Current module | Decision |
|---|---|
| `orch_event`, `orch_scheduler` | Keep; strengthen lifecycle/overflow and exact note-off tests. |
| `orch_tonnetz` | Keep as user-directed harmony/voicing input. |
| `orch_arp_pattern` | Keep as optional note-order/pattern tool. |
| `orch_arp` | Reframe as articulation/ornament event preparation; expand only from instrument capabilities. |
| `orch_conductor` | Keep the deterministic base; redesign outputs as performance cues, not just velocity scaling. |
| `orch_performance` | Keep concept; make section mapping canonical and add player state. |
| `orch_instrument_preset` | Evolve into instrument definitions and playable profiles, not synth presets. |
| `orch_engine` | Major redesign; remove generic waveform voice as the production sound source. |
| `orch_reverb` | Keep as the sole shared FX processor; fix section-routing ownership and profile on target. |
| `orch_space_control` | Keep; connect to the single shared reverb and FM1 UI. |
| UI documentation | Rework labels and page responsibilities around score, sections, players, conductor, performance and room. Avoid synth-oriented envelope-centric framing. |
| HAWK CHUA integration | Keep only boot/audio/MIDI/display/control/platform services; do not import its synth voice architecture. |

## 3. Target ORCH architecture

```text
Live MIDI / user sequence / Tonnetz / external clock
                    |
          Canonical event timeline
                    |
      Score parts and orchestral assignment
                    |
     Conductor + section performance cues
                    |
        Divisi and player allocation
                    |
      Instrument-specific articulation
                    |
   Family excitation + body/tone formation
                    |
          Section mix / seating
                    |
       ONE shared stereo orchestral room
                    |
             FM1 stereo output
```

The audio callback performs only bounded player rendering, section accumulation, shared reverb and output. Composition, score interpretation, player planning, UI and event generation remain outside the per-sample loop.

## 4. Instrument implementation order

1. **String section first:** bowed sustain, bow-energy/dynamic response, controlled vibrato, legato transition, détaché/staccato and pizzicato as a distinct excitation mode.
2. **Woodwinds:** breath-energy response, family-specific attack/noise, register-dependent tone, tongued and legato behavior.
3. **Brass:** pressure/energy response, register-dependent brightness, soft/firm attacks and supported legato transitions.
4. **Percussion:** instrument-specific transient/body/decay, with bounded repeated strokes where appropriate.
5. Expand the roster only when each instrument has a meaningful profile and listening-test evidence.

Use economical hybrid models and shared read-only tables. Do not promise full acoustic realism or a fixed polyphony number before listening and FM1 profiling.

## 5. Required tests before calling it a playable orchestra

- Two or more overlapping notes retain independent note IDs and correct note-off behavior.
- Divisi can distribute a part among configured players without losing source-event identity.
- One part cannot silently steal another section's protected capacity.
- Section assignment is identical in conductor, allocator, mixer and reverb.
- CC11 controls continuous phrase expression without being reduced to note-on velocity.
- CC2 affects only instruments whose profile supports breath/pressure semantics.
- Instrument profiles produce audibly distinct family behavior and articulation.
- Live MIDI, Tonnetz, sequence and ARP all traverse the same event pipeline.
- Full-ensemble dry mix remains stable; shared reverb adds a controlled stereo tail.
- Host stress tests cover event bursts, note-off storms, voice exhaustion and bounded render work.
- AC79 target build, linker map, DMA deadline, CPU/RAM and physical FM1 listening tests pass.

## 6. Phase A implementation progress (2026-12-15)

The first corrective code changes are now present on this branch:

- `orch_engine_t.part_section[]` is the audio renderer's section source; the hard-coded `part >> 1` reverb grouping has been removed.
- `orch_performance_update()` synchronizes the configured part-to-section map into the engine before applying conductor expression, so section control and shared reverb sends use the same assignments.
- A full voice pool no longer steals a held/active note. Allocation prefers a free slot, then a release-tail voice from the same section, then another release-tail voice. If every slot is sounding, the incoming note is rejected and counted rather than cutting another orchestral line.
- Voice state now carries a virtual player ID, and the scheduler preserves `event.player` through note dispatch. The legacy direct note-on API remains available and marks its player as unassigned (`0xff`).
- The performance layer now owns 32 bounded virtual-player slots, with four default players per part. `orch_scheduler_dispatch_performance()` allocates a player only when a NOTE_ON becomes due and releases that same player on the matching NOTE_OFF. This makes generated duration NOTE_OFFs safe and supports basic divisi without assigning players prematurely while events wait in the queue.
- Player pools are configurable per part, checked for overlap and range overflow, and round-robin allocate among currently free players. If a part has no free player, its new event is rejected rather than silently stealing another part's player.
- Conductor phrase dynamics now shape continuous section expression (CC11) rather than scaling MIDI note velocity. Velocity remains the player's attack-intent input; phrase shaping is a sustained performance cue.
- Host tests were updated for section synchronization, player identity and the no-active-note-steal rule. CI is running for these changes; no target FM1 build has been claimed.

This is ownership groundwork, not the finished player/divisi allocator. The generic waveform renderer remains a temporary prototype and must still be replaced by instrument-specific models.

## 7. Work plan and status truth

Implementation specification: [CPU-efficient full-orchestra instrument implementation plan](INSTRUMENT_IMPLEMENTATION_CPU_PLAN.md). This is the governing Phase B–E DSP plan: four shared family renderers, data-driven instrument profiles, economy/standard/solo quality tiers, section-shared processing and measured full-ensemble limits.


This audit is a code/design review, not a claim that the redesign is already implemented. The current code contains early family-specific excitation renderers and orchestral control, but remains a portable prototype until its latest changes pass CI, target build, CPU/RAM measurement and physical listening.

Next implementation phases:
- **A — Correct ownership:** canonical orchestra/section/part/player data model; unify section routing; define allocator policy.
- **B — Family excitation:** improve the current shared string, wind, brass and percussion renderers with register-aware spectral selection and instrument articulation lifecycle.
- **C — Ensemble performance:** conductor cues, CC11/CC2 semantics, divisi and player coordination.
- **D — Additional families:** woodwinds, brass, percussion.
- **E — Mix and room:** section buses, one shared reverb, measured headroom.
- **F — UI and FM1:** map six pages to orchestral concepts and wire platform controls.
- **G — Validation:** host regression, target build, DMA/CPU/RAM measurements and physical listening.

Until these pass, describe ORCH as a host-tested orchestral control prototype, not a working FM1 orchestra or flashable release.


## 8. FM1 beta integration update (2026-12-16)

A separate test candidate now exists at [`Plieuw/hawk-chua:orch/beta-0.2.0`](https://github.com/Plieuw/hawk-chua/tree/orch/beta-0.2.0), with draft [PR #9](https://github.com/Plieuw/hawk-chua/pull/9). It extends the HAWK-side renderer with primary controls for all six ORCH pages, per-part pan/range, CC11/CC2 readback, Tonnetz lane-mask/register focus, and SELECT-switched shared-room section sends. One static stereo Schroeder room is connected to the four part buses; no other FX were added. Its feedback and damping coefficients are now cached on control updates, removing coefficient divisions from the per-sample room loop.

The platform beta still uses the HAWK branch's earlier ORCH engine/sequence implementation. It is not yet a full source/API reconciliation with this repository's canonical portable engine, and it does not yet include versioned scene persistence or the independent chord-ARP-pattern module. The latest strict C99 host tests and ASan/UBSan workflow passed; the JieLi target firmware build and hardware CPU/RAM/DMA/listening validation remain pending. Do not treat the beta as release-ready until those checks pass.

## 5. Dry-render CPU follow-up

The portable renderer has two entry points: a dry render and a render that feeds the shared stereo room. Section-bus accumulation is only needed by the latter. The dry-only path now skips both per-frame clearing of the eight section accumulators and per-voice section lookup/accumulation.

This is a source-level reduction in work only when the caller uses `orch_engine_render()`. The integrated `orch_engine_render_reverb()` path still clears and accumulates all four section buses and passes them to the same shared reverb exactly as before. Voice samples, envelopes, pitch, pan, expression, note ownership and output saturation are unchanged.

The engine host test continues to exercise dry rendering and now also exercises the integrated shared-room entry point. This does not quantify cycle savings: benchmark the target build and worst-case active-voice arrangements on the FM1 before assigning a CPU percentage or changing the voice limit.


## Brass downbeat articulation refinement

The existing conductor downbeat accent now also tags French horn, trumpet, trombone and tuba NOTE_ON events as MARCATO. The engine resolves that articulation at NOTE_ON through its existing profile-aware attack-duration calculation: horn/trombone use their established divisor and trumpet/tuba their own. This adds no voice state, sample-loop branch, oscillator, table, buffer, heap use or FX. Non-brass presets and NOTE_OFF events remain unchanged. The articulation is only applied in the conductor-downbeat event path; ordinary legato notes keep their preset articulation.

## 6. Stable instrument-family ownership follow-up

A score part must not change family underneath a sounding note. The direct/legacy NOTE_ON API now checks for an active voice on the requested part before accepting a family change. If the part is still sounding (including its release tail), the new event is rejected and counted; existing notes, cached spectra, envelope settings and note ownership remain untouched.

When the part is silent, a legacy caller can still select a different family. In that case the engine changes the part family, resets its model profile to a valid family default (violin, flute, horn or timpani), and loads that family's default envelope before creating the new voice. Normal preset-based assignment continues to select the exact instrument profile. This is a bounded NOTE_ON-time scan of at most 16 voice slots; no per-sample work, memory, tables or FX are added.

This is an interim compatibility guard, not a replacement for an explicit score-part/instrument assignment transaction. The platform should use `orch_preset_apply()` when assigning a concrete instrument, and should not rely on changing families by sending a different family with an arbitrary note event.

## 7. Preset changes respect live part ownership

The preset application boundary now checks whether the target part still owns any active voice. A different preset is rejected until the last voice and release tail for that part have ended. Reapplying the exact same preset remains a harmless success. This keeps one score part from sounding as two different instrument profiles during a transition and prevents active voices from retaining stale timbre while the part's control state changes underneath them.

The check scans the fixed 16-voice pool only when a preset is applied. It adds no per-sample work, per-voice state, tables, buffers, heap use or FX. The portable UI/platform layer must handle a rejected change as pending/deferred or ask the user to release the part; it must not report a preset change as successful.


## UI preset changes during live notes

The HOME preset encoder now queues a requested preset per part when the engine rejects the change because that part still owns a sounding voice or release tail. The displayed active preset remains unchanged and the HOME view shows `WAIT` with the requested preset value. The bounded pending mask supports independent requests on multiple parts; a newer request for the same part replaces its pending request.

`orch_ui_present()` automatically calls `orch_ui_service_pending_presets()` before taking the LCD/LED snapshot. This is the intended main-loop presentation path, deliberately outside the audio callback. Platforms that use a custom presentation path must call the service explicitly from their control loop. It retries each pending part, and only after the engine accepts the preset does it update the performance profile, all Tonnetz lanes routed to that part, and their voice-leading history. The pending flag is then cleared. A failed retry leaves the request pending. No heap allocation, new audio state, or sample-loop work is introduced.

Host UI tests cover request visibility, preservation of the active preset while a note/release tail is present, and successful application after the release tail ends. FM1 adapter integration must call the service from its control loop; physical UI timing and target memory/CPU remain to be validated.


## Conductor-to-dual-table timbre path

The conductor's phrase arc produces a bounded brightness/timbre cue (CC74). The performance layer distributes that cue by the configured section map to each part; the engine recalculates the active voice's secondary-table weight from its cached register-seam base weight and profile-specific CC74 sensitivity. Both table reads share one phase accumulator. This changes spectral colour without pitch modulation, a second oscillator, or a new effect.

The added host integration test holds a string note across phrase-edge and phrase-centre updates and verifies that the secondary-table mix changes while oscillator phase remains unchanged. This validates the control path at host level; it does not claim subjective acoustic realism or measured FM1 cycle cost. Percussion remains outside this melodic table-morph path.
