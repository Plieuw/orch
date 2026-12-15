# Reverb Source Review and Cherry-Pick Decisions

## Scope

Compare public DSP implementations for the ORCH shared orchestral reverb on the M-VAVE FM1 (JieLi AC79, nominal 44.1 kHz stereo I2S, 128-frame DMA half-buffers). The goal is not to import a desktop plugin or an entire framework. Select small, audibly useful algorithms and adapt them to the existing FM1 audio path.

The ORCH repository currently contains architecture and planning documents, not a buildable firmware target. Therefore this review makes source-selection decisions; it does not claim that external code has been integrated or benchmarked.

## Candidates inspected

### 1. Mutable Instruments Clouds — Griesinger / Dattorro-style plate tank

Source:
- `clouds/dsp/fx/reverb.h`
- `clouds/dsp/fx/fx_engine.h`
- `clouds/dsp/fx/diffuser.h`
- Repository: https://github.com/pichenettes/eurorack

License: MIT, stated in the inspected source headers.

Topology:
- Four allpass diffusers on the input.
- Two feedback branches, each with two allpass stages and one long delay.
- Low-pass decay inside the feedback paths.
- Slow delay modulation for a less static tail.
- Stereo output.

The reference reserves ten delay regions whose lengths sum to 16,375 samples; the delay engine adds nine guard positions, filling a 16,384-word circular buffer. The engine's 12-bit format stores each sample in a 16-bit word: about 32 KiB at the original 32 kHz timing.

Important integration constraint: the source depends on Mutable Instruments' separate `stmlib` git submodule and its custom `FxEngine`, frame types and oscillator helpers. Copying `reverb.h` alone will not build. ORCH should port the topology and only the required small primitives into its own fixed-buffer implementation, retaining the MIT notice. Do not import the whole framework.

**Decision: primary sound-design donor.** This is the best fit found for a musical plate/hall-like orchestral tail: dense diffusion, stereo output and a compact fixed delay pool. Adapt delay lengths for the FM1 rate and verify the resulting memory use. At 44.1 kHz, simple proportional scaling of the 32 kHz delay lengths implies roughly 22.6k delay words, or about 45 KiB at 16 bits, before pre-delay. That remains compatible with the 64 KiB planning reserve if the implementation is carefully packed and bounded.

### 2. Existing Hawk Chua FM1 shimmer / FDN reverb

Source:
- `Plieuw/hawk-chua/firmware/src/shimmer.c`

License: the inspected source carries GPL-3.0-only WITH GPL-3.0-linking-exception terms. Confirm the exact file and repository license before copying any code.

Topology and resource facts from the earlier FM1 source inspection:
- Four-line feedback-delay network.
- Early reflections and diffusion allpasses.
- Damping and stereo return.
- Optional pitch-shifted feedback; zero shimmer gives the plain reverb mode.
- 27,913 16-bit samples of delay storage, or 55,826 bytes (about 54.5 KiB), at a quarter-rate network of 11.025 kHz.

**Decision: retain as the FM1-native benchmark and fallback candidate.** It is the strongest known platform-fit reference because it already runs in an FM1 firmware tree. Compare its sound, worst-case render time and linker-map footprint against the Clouds-derived prototype. Do not assume its current CPU cost is acceptable when the orchestra is also active.

### 3. velipso/sndfilter — Progenitor2-derived reverb

Sources:
- https://github.com/velipso/sndfilter/blob/master/src/reverb.c
- https://github.com/velipso/sndfilter/blob/master/src/reverb.h

License: 0BSD.

Strengths:
- Detailed early reflections.
- Multiple allpass orders, modulated stages, filtering, DC removal and oversampling.
- Component-oriented sample-by-sample processing.

Resource concern:
- The public header alone declares a 32,768-float noise buffer (128 KiB), plus multiple large float delay arrays. That already exceeds ORCH's entire 64 KiB reverb reserve before other state is counted.

**Decision: do not port the complete implementation.** Borrow only selected design ideas (early-reflection tap patterns, damping behavior and modulation safeguards) and re-implement compactly if listening tests show a clear benefit. The 0BSD license is permissive, but memory fit is not.

### 4. tpt-solutions/tpt-dsp — Freeverb and convolution references

Sources:
- https://github.com/tpt-solutions/tpt-dsp/blob/master/tpt-dsp-audio/src/freeverb.rs
- https://github.com/tpt-solutions/tpt-dsp/blob/master/tpt-dsp-audio/src/reverb.rs

License: MIT OR Apache-2.0.

Strengths:
- Clear separation of comb and allpass stages.
- Stereo decorrelation via separate delay networks.
- Allocation-free processing after construction.
- Input sanitization and subnormal flushing in the convolution path.
- A no_std-capable Rust core exists.

Limitations:
- The audio implementation is Rust and uses `Vec`-backed delay lines at construction; ORCH's current firmware target is C/C++.
- The convolution wrapper adds one processing block of latency and is not the preferred first FM1 reverb.

**Decision: use as a design and test reference, not a direct code dependency.** Cherry-pick the explicit stereo decorrelation, finite-value handling and no-allocation-in-the-hot-path rules into ORCH's implementation.

### 5. Espressif ESP-ADF reverb

Source:
- https://github.com/espressif/esp-adf-libs/blob/master/esp_audio_effects/include/esp_ae_reverb.h

The inspected API documents a Freeverb-style network (eight parallel damped combs followed by four allpasses), 16/24/32-bit sample formats, interleaved and deinterleaved operation, wet/dry control and pre-delay.

The header identifies its license as `LicenseRef-Espressif-Modified-MIT`; this is not automatically equivalent to plain MIT.

**Decision: do not copy source until the full modified license is reviewed.** Its API and parameter coverage are useful references.

### 6. Curated FDN research

Source: https://github.com/dcgale/fdn-reverbs

This is a research/reference collection rather than a drop-in FM1 engine. It points to modern FDN and scattering-delay-network work, including decorrelation and frequency-dependent attenuation.

**Decision: keep as a research reference for a later FDN refinement, not as the first implementation.**

## Cherry-pick plan for ORCH

The first ORCH reverb prototype should combine selected ideas rather than wholesale-copy one project:

| ORCH component | Donor / basis | Decision |
|---|---|---|
| Main late-field topology | Clouds Griesinger / Dattorro | Adapt four input diffusers plus two feedback branches |
| Delay-memory strategy | Clouds fixed shared pool | Reimplement with statically allocated FM1-compatible memory |
| Stereo decorrelation | TPT Freeverb design principles | Preserve independent L/R late-field paths |
| Early reflections | Hawk Chua and sndfilter design ideas | Add a small, bounded tap set if budget allows |
| Damping / decay | Clouds + Hawk | Frequency-dependent tail damping, smoothed controls |
| Pre-delay | Espressif API concept | Add a bounded shared pre-delay before the tank |
| Robustness | TPT design principles | Finite-value guards, bounded feedback, no allocation in audio callback |
| Section placement | ORCH-native | Separate sends for strings, winds, brass and percussion |
| Dry path and bypass | ORCH-native | Independent dry path; normal bypass stops new input but preserves tail |

## Memory decision

Keep the existing **64 KiB shared-reverb reservation** as the hard planning ceiling.

- The Clouds reference topology needs approximately 45 KiB of 16-bit delay storage when its original 32 kHz timings are scaled directly to 44.1 kHz.
- This leaves approximately 19 KiB for a bounded mono pre-delay, alignment/guard space and implementation margin.
- The Hawk Chua implementation uses about 54.5 KiB in its own quarter-rate configuration and remains a comparison target.
- Do not allocate both complete engines simultaneously. Use one selected reverb engine and one shared memory region.
- The final amount must be verified from the actual linker map, not inferred from source declarations alone.

If the Clouds-derived prototype cannot fit safely, first reduce pre-delay or use a measured lower internal reverb rate. Do not silently take memory from the voice allocator or note-event system.

## Evaluation gate

Before selecting the final engine, render and measure both the Clouds-derived prototype and the existing Hawk FDN on the same FM1 build:

1. Impulse response and energy-decay curve.
2. Stereo correlation and mono fold-down.
3. Dense sustained string chords and short staccato passages.
4. Separate section-send tests.
5. Parameter movement during a long tail.
6. Worst-case CPU load with maximum planned voice count.
7. Actual linker-map memory and DMA underrun/late-buffer counters.

The winning engine is the one that sounds more convincing at the measured FM1 cost, not the one with the most features or the most elaborate topology.

## Current decision

Prototype the Clouds-derived Griesinger/Dattorro tank first, while keeping Hawk Chua's FM1-native FDN as the A/B benchmark. Do not import the full sndfilter Progenitor2 state or a Rust/ESP framework. The reverb remains one shared orchestral room with section sends and a protected dry path.
