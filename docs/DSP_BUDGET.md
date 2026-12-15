# ORCH DSP and Memory Budget

## Purpose

This document records the verified M-VAVE FM1 reference configuration and the initial resource reservations for ORCH. It separates source-code facts from planning targets and from measurements that still need to be made on hardware.

## Verified FM1 reference baseline

The inspected `Plieuw/fm1pokoe` and `Plieuw/hawk-chua` sources use the JieLi AC79 platform and the following audio architecture.

| Item | Source-backed value | Notes |
|---|---:|---|
| Audio output | Stereo I2S / ALNK0 to external codec | Double-buffered DMA |
| Internal render format | Q15 stereo | Interleaved L/R in the reference renderer |
| I2S output format | 24-bit left-justified | Converted from Q15 before DMA |
| Nominal sample rate | 44,100 Hz | Reference comments note an actual I2S clock near 44,117.6 Hz |
| DMA half-buffer | 128 frames | Approximately 2.9 ms per half at nominal rate |
| Render/control block | 32 frames | Approximately 0.73 ms per block |
| Reference synth voice count | 4 | Project setting, not a measured silicon limit |
| Main memory region | 72 KiB RAM for .data/.bss | Interrupt-touched small state |
| Large buffer pool | 360 KiB | Delay lines, engine memory and other large buffers |
| Second core | Present on AC79 | Must be treated as guarded/optional; do not assume it is always available |

The audio ISR measures render time and load. The reference firmware also contains overload handling and quality-lightening behavior. ORCH must preserve the DMA deadline and never depend on an unverified second-core scheduling assumption.

## Initial memory reservation

The existing `hawk-chua` shimmer/reverb implementation provides a useful concrete reference. Its delay storage is:

- 4 delay lines × 4,800 samples maximum;
- 142 + 379 samples for diffusion allpasses;
- 4,096 samples for pitch-shift storage;
- 4,096 samples for early reflections;
- total: 27,913 16-bit samples = 55,826 bytes (about 54.5 KiB).

It runs its delay network at a quarter of the nominal audio rate (11.025 kHz). This is an existing implementation's storage size, not a claim about ORCH CPU use or final sound quality.

### ORCH planning reserve

| Subsystem | Initial pool reservation | Status |
|---|---:|---|
| Shared stereo reverb | 64 KiB | Reserved design allowance, based on the existing ~54.5 KiB delay storage plus margin |
| Remaining large pool | 296 KiB | Must cover voices, synthesis state, section buffers, other effects and safety margin |

The 64 KiB reserve is not to be consumed by additional voices or unrelated effects. Confirm the final linker map and actual `.pool` usage before fixing polyphony. If the selected reverb topology needs more memory, revise the budget explicitly rather than silently taking memory from note/event correctness.

## Reverb topology selection update

The 64 KiB reservation is retained as a hard planning ceiling, but the preferred prototype has changed after reviewing external sources:
- Primary prototype: Clouds Griesinger/Dattorro topology, adapted to fixed FM1 buffers. The source's 16,384-word 12-bit delay pool is approximately 32 KiB at 32 kHz. Direct scaling of its delay times to 44.1 kHz is approximately 22.6k words / 45 KiB using 16-bit storage, before pre-delay.
- A/B reference: existing Hawk Chua FM1 FDN, approximately 54.5 KiB of delay storage in its quarter-rate configuration.
- Do not instantiate both full engines simultaneously; they share the reserved region in alternative builds/configurations.
- Final pre-delay capacity and guard space are decided only after the actual fixed-buffer implementation and linker map are available.

## Processing-time budget

At 44.1 kHz:

- 128 frames per DMA half-buffer gives approximately 2.90 ms to complete the half.
- 32 frames per render/control block gives approximately 0.73 ms per block.
- A quarter-rate reverb network processes approximately 11.025k samples per second, but its CPU cost still needs measurement on the target build.

The first performance target is to keep worst-case rendering comfortably below the DMA deadline, including dense chords, articulation changes, stereo mixing and reverb tails. Do not set maximum player count from the idle or average-load result alone.

### CPU priority

1. Correct event ordering, pitch, note-off and voice lifecycle.
2. Finish the audio half-buffer before DMA needs it.
3. Preserve a usable dry signal and stable shared reverb tail.
4. Maintain core instrument tone and section balance.
5. Spend remaining headroom on optional player micro-variation, ornaments, secondary resonances and extra diffusion.

When load rises, reduce optional detail before sacrificing note correctness or the shared room. Reverb's reserved memory is protected, but its optional shimmer/modulation/diffusion detail may be reduced in an explicitly defined quality tier.

## Measurement plan

Record these values from a real FM1 build:

- maximum and average audio ISR execution time;
- CPU load at 1, 2, 4, 8, 12 and 16 active voices, including a balanced four-per-part arrangement and a single-part stress case;
- load with all sections active and with the reverb at short and long decay;
- reverb-only CPU cost and memory footprint;
- worst-case load while moving reverb parameters;
- DMA late/underrun counters;
- stack high-water marks for both cores;
- linker map: `.data`, `.bss`, `.pool`, stack and reserved regions.

Repeat with the second core enabled and disabled. A result from one configuration must not be generalized to all FM1 units.

## Rules

- No dynamic allocation, blocking locks, file I/O or synchronous logging in the audio callback.
- Allocate and clear delay memory outside time-critical rendering, or clear it incrementally with bounded work.
- Smooth parameters; never clear or resize live delay buffers when a knob moves.
- Keep the dry signal independent from the wet processor.
- Reverb feedback must be bounded and stable.
- Keep enough pool and CPU margin for the complete orchestra, not just the first string prototype.
- Do not claim a voice count or CPU percentage until the actual ORCH build has been measured on the target hardware.

## Parameter processing budget and legacy migration

The HAWK CHUA control inventory is mapped for ORCH in `Plieuw/hawk-chua/docs/ORCH_PARAMETER_MIGRATION.md`. This is a migration contract, not a claim that every destination is wired yet.

Parameter handling is split by cost and ownership:

| Layer | Work allowed | Work excluded |
|---|---|---|
| UI/control loop | 0–127 decoding, preset migration, range validation, coefficient target calculation, smoothing target updates | Audio rendering, per-sample curves |
| Event/control boundary | MIDI CC routing, part/channel resolution, articulation decisions, Tonnetz metrics, bounded event scheduling | Heap allocation, blocking locks |
| Audio block boundary | Apply smoothed gain/mix/parameter targets; update inexpensive coefficients | Delay-memory clearing/resizing, expensive analysis |
| Per sample | Fixed-point phase, envelope, excitation/expression gain, bounded voice sum, shared effect recurrence | Floating point, string/table lookup by name, random orchestration decisions |

### Parameter ownership

- **CC11 expression** is the musical level after excitation.
- **CC2 breath** is instrument-family excitation pressure (bow energy, breath pressure or strike/excitation), not a duplicate volume control.
- **CC7** is channel/part volume; **CC10** is part position.
- **Velocity** remains the note-on dynamic input and may optionally influence profile-aware timbre/attack through explicit user mapping.
- **Part profile** owns baseline envelope, register and articulation capabilities. Optional ADSR macros are offsets over that baseline, not a global replacement.
- **Tonnetz** owns source pitches and harmonic path. ARP only articulates those source events. The conductor owns bounded performance shaping, never note/harmony edits.
- **Space/reverb** is shared after section mixing. Section sends feed one stereo bus; no per-player reverb instances.

### Smoothing and overload

Reuse the firmware's existing block-ramped gain/mix approach for master gain, CC7, CC11, CC2, section sends and wet level. Smooth slowly changing filter/damping/decay coefficients at control/block rate. Never smooth event timestamps, pitch identity or note-off ownership.

When the measured budget is exceeded, shed in this order: optional ornaments, player micro-variation, optional transient/noise detail, secondary resonators, optional modulation FX. Never shed source notes, note-offs, event ordering, pitch correctness, dry signal or reverb stability.

No new numeric CPU allowance is assigned to these parameters until profiling measures the actual worst-case cost on the FM1 target. The existing 64 KiB reverb reserve remains protected.

## Profile-aware envelope cost and ownership

The first HAWK CHUA ORCH engine now uses per-instrument envelope defaults and per-part overrides (see `Plieuw/hawk-chua/docs/ORCH_ENVELOPES.md`).

- Sustained strings, winds, brass and organ use attack / optional hold / decay / sustain / release.
- Plucked and struck instruments use a one-shot attack/decay contour; a note-off may damp the remaining tail.
- Each voice snapshots the selected part envelope on note-on. CC2 remains excitation and CC11 remains expression; neither is folded into ADSR.
- Times are converted from milliseconds to 44.1 kHz frame counts at note-on. Fixed-point ramp increments are calculated outside the sample loop.
- Per-sample envelope cost is bounded integer ramp arithmetic and stage transitions. No floating point, division, allocation, locks or lookup by instrument name.
- User overrides are per part and resettable to the instrument profile. A profile change updates the baseline only when no override is active.
- FM1 UI/preset persistence and target timing/CPU validation remain open. No target load claim is made before hardware profiling.


## Repository / firmware capacity distinction (2026-12-15)

Do not conflate compile-time capacities across the two repositories:

- The portable renderer in this ORCH repository currently declares `ORCH_MAX_VOICES=8`.
- The separate HAWK CHUA integration branch has a 16-slot firmware-side configuration with a four-voice per-part policy in that integration branch.
- Neither value is a measured stable FM1 polyphony result. The target must be profiled with the actual reverb, all active sections, worst-case note transitions and the final linker map.
- Profile-aware A-H-D-S-R / one-shot A-D envelope controls are documented in the HAWK CHUA integration notes. Do not assume the same public UI/control API is already wired in this portable ORCH repository.

The 64 KiB shared stereo reverb reservation applies to the complete orchestra, regardless of which repository contains the current integration code. It is not a per-part or per-voice allowance.
