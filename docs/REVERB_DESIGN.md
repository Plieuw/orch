# ORCH Shared Reverb Design

## Purpose

ORCH should sound like an orchestra performing in one coherent acoustic space. Reverb is therefore a shared mix-stage subsystem with per-section sends, not a separate effect instance for every virtual player.

The direct sound remains clear and controllable. Reverb adds distance, depth and ensemble cohesion without washing out attacks or blurring fast passages.

## Signal flow

```text
Player voices
    |
Instrument / section shaping
    |---------------------- dry -----------------------------|
    |                                                        |
    +--> section send levels --> send sum --> early reflections
                                      |             |
                                      |        diffusion network
                                      |             |
                                      +--------> late reverb network
                                                    |
                                               stereo return
                                                    |
Dry section mix --------------------------------> master mix
                                                    |
                                                output stage
```

The section send stage should expose independent send amounts for strings, woodwinds, brass and percussion. The first prototype may use fewer buses if memory or CPU requires it; the routing interface should not need redesign when buses are added.

## Reverb topology roadmap

### Stage A — efficient, musical first implementation

Start with a Moorer/Freeverb-family algorithm:

1. Optional short pre-delay.
2. A small set of early-reflection taps with non-uniform spacing and levels.
3. Parallel feedback comb/damped-delay lines for the late field.
4. Series allpass diffusion stages to increase echo density.
5. Separate, decorrelated left/right delay paths.
6. Wet return mixed with the always-available dry master.

Use delay lengths selected to avoid obvious periodic ringing. Put frequency-dependent damping inside the feedback paths so high frequencies decay sooner than low frequencies.

### Stage B — refinement if profiling allows

Evaluate a compact feedback-delay network (FDN) if it materially improves smoothness and stereo envelopment at an acceptable cost. It is not a prerequisite for the first playable orchestra.

Do not jump to convolution reverb for the first FM1 implementation. Its memory and processing cost, plus impulse-response storage, need a separate justification.

## Controls

| Control | Behavior |
|---|---|
| Room / size | Changes the perceived space and late-field delay scaling |
| Decay / RT60 | Controls how long the tail takes to fade |
| Damping | Controls high-frequency absorption in the tail |
| Pre-delay | Separates direct attacks from the reverberant field |
| Width | Controls stereo decorrelation, without changing mono compatibility |
| Wet | Master reverb return level |
| Section sends | Sets how strongly each section excites the shared room |

Use smoothed parameter targets. Do not clear or resize live delay buffers when a knob moves. If delay scaling is required, crossfade between safe read positions or use a bounded interpolation method.

## Mix and musical behavior

- Keep the dry signal independent of the reverb processor.
- Preserve transient clarity: short pre-delay and conservative early-reflection level are useful defaults for fast orchestral passages.
- Give sustained strings enough send to blend the section, while keeping percussion and sharp attacks controllable.
- Allow section sends to be automated by the user's dynamics and expression data. The conductor may coordinate a shared phrase swell, but it must not autonomously rewrite notes.
- A normal reverb bypass closes the input send while allowing the tail to finish naturally.
- Provide a hard bypass only as an explicit emergency or CPU-saving option.
- Keep reverb return headroom; do not let long tails accumulate into clipping.
- Maintain mono compatibility and test the stereo image at both narrow and wide settings.

## CPU and memory policy

Reverb receives a reserved budget before the maximum polyphony target is finalized.

The budget must include:
- delay-line storage for both channels;
- filter and diffuser state;
- pre-delay and early-reflection storage;
- per-block processing time;
- parameter smoothing and stereo mixing overhead.

Potential savings, to be measured rather than assumed:
- process the late tail at a lower internal rate if aliasing and bandwidth tests remain acceptable;
- use compact sample storage for delay lines where the target processor and signal path support it;
- share delay networks across all players;
- keep modulation slow and low-cost;
- offer quality tiers that reduce optional diffusion or modulation before reducing the core room tail.

No numeric RAM or CPU claim is made until the actual ORCH target board, audio sample rate, block size, compiler settings and firmware callback are confirmed.

## Real-time safety

- No heap allocation, blocking locks, file access or logging in the audio callback.
- Delay buffers are allocated and initialized outside the callback.
- Processing cost is bounded for every sample/block.
- Parameter updates are transferred safely from the control side.
- Denormals, runaway feedback and non-finite values must be prevented.
- Feedback coefficients must remain safely below instability.
- Reverb must never delay note events or note-off delivery.
- If the effect reaches its CPU ceiling, degrade optional modulation/diffusion first; preserve the dry path and stable late tail.

## Verification

1. Impulse test: inspect early reflections, decay envelope and stereo decorrelation.
2. Sustained-note test: verify smooth high-frequency damping and no runaway feedback.
3. Dense chord test: check clarity, headroom and tail buildup.
4. Fast staccato test: verify attacks remain distinct.
5. Mono fold-down test: confirm no severe cancellation.
6. Parameter-motion test: move size, decay, damping, pre-delay and width during playback; listen for clicks or buffer discontinuities.
7. CPU/RAM test: measure the effect alone and with the maximum planned player load on real hardware.
8. Bypass test: confirm normal bypass preserves the existing tail and hard bypass behaves predictably.

## Existing FM1 reverb reference

The inspected `Plieuw/hawk-chua/firmware/src/shimmer.c` already contains a useful shared-room reference: a four-line feedback-delay network, early reflections, diffusion allpasses, damping, stereo output and optional pitch-shifted feedback. With the shimmer amount at zero it operates as a plain reverb; room profiles include HALL, TEMPLE, CATHEDRAL and MOSQUE.

Its delay storage is declared as 27,913 16-bit samples (55,826 bytes, approximately 54.5 KiB), processed at a quarter rate of 11.025 kHz. This is a concrete memory reference for the FM1, not a measured ORCH allocation or CPU benchmark. The ORCH planning reserve is **about 64 KiB in the large pool** for the shared reverb subsystem, including working margin; confirm the actual linked section size before treating that reserve as available.

Use this implementation as a design and profiling reference, not as permission to copy code without checking its GPL-3.0-only WITH GPL-3.0-linking-exception terms and ORCH's licensing.

## External implementation review

A comparison of additional GitHub implementations is documented in [REVERB_SOURCE_REVIEW.md](REVERB_SOURCE_REVIEW.md).

Current preferred prototype: adapt the MIT-licensed Mutable Instruments Clouds Griesinger/Dattorro topology (four input diffusers and two feedback branches) into ORCH's own fixed-buffer code. Keep the existing FM1 Hawk Chua FDN as the platform-native A/B benchmark. Do not copy the full Progenitor2 implementation from sndfilter: its declared 32,768-float noise buffer alone is 128 KiB. Rust and ESP-ADF implementations are design references, not direct dependencies for the current firmware target.

The 64 KiB reverb reservation remains the planning ceiling. The Clouds delay topology uses about 32 KiB at its original 32 kHz timing; direct timing scaling to 44.1 kHz implies about 45 KiB of 16-bit delay words before pre-delay. This estimate must be checked against the actual ORCH linker map and target build.

## Current decision

The shared reverb subsystem is part of the target architecture from the beginning. Its exact implementation and numerical budget remain open until the real FM1 target and audio engine are verified.
