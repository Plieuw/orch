# ORCH shared orchestral reverb

## Design

ORCH uses one shared stereo room return for the ensemble. The effect is a
fixed-point Schroeder network: four parallel damped feedback combs per channel,
followed by two allpass diffusion stages per channel. A small symmetric
cross-feed widens the stereo field.

The DSP is deliberately bounded for the FM1-class target:

- 44.1 kHz, one sample per section per call.
- Q15 integer processing; no floating point, heap allocation, locks, or callbacks.
- Feedback and damping coefficients are precomputed when room parameters change; the per-sample comb/allpass loop performs no coefficient divisions.
- Four independent section sends: bass, cello, viola, violin.
- One shared room, not a separate reverb per voice or per part.
- Configurable room size, decay, damping, wet return, and section sends.
- Explicit clear operation for preset changes / panic / transport stop.

## Memory

The fixed delay storage is:

- Comb storage: 2 channels × 4 lines × 1,379 samples × 2 bytes.
- Allpass storage: 2 channels × 2 lines × 569 samples × 2 bytes.
- Delay indices, lengths, damping state, and controls are additional small state.

The delay arrays consume 26,616 bytes. The complete orch_reverb_t state is
bounded below the reserved 64 KiB reverb budget; the host test asserts this at
compile/run time. This is a conservative static allocation, not an instruction
to consume the entire 64 KiB reserve.

## Engine connection

orch_engine_render_reverb() is the integrated render path. It preserves the
existing dry-only orch_engine_render() API and routes the eight engine parts
to four section buses in pairs:

| Engine parts | Reverb section |
|---|---|
| 0–1 | Bass |
| 2–3 | Cello |
| 4–5 | Viola |
| 6–7 | Violin |

Each section bus is independently scaled by its send before entering the shared
room. The wet return is added to the dry stereo orchestra with saturation.

The platform adapter must call the integrated function once per audio block
and retain one orch_reverb_t instance for the lifetime of the engine. Do not
instantiate a reverb in each voice, preset, UI page, or DMA callback.

## Control mapping

The SPACE page should expose four primary controls (room, decay, damping, wet)
and a secondary four-section send view. Values are 0–127. The defaults are
moderate room size, medium-long decay, restrained damping, 30/127 wet, and
38/127 sends. Preset changes should update parameters without clearing the
delay memory; an explicit clear is reserved for user-requested reset or
reinitialization.

## Validation status

Host tests cover state size, section-send isolation, delayed stereo return,
tail persistence, clear / zero-wet behavior, and the engine-to-reverb path.
The host test does not prove AC79 CPU headroom, DMA timing, audio quality on
the FM1 DAC, or target RAM placement. Those remain target-build and hardware
validation items. The implementation is not yet a standalone flashable FM1
firmware image.


## SPACE-page control contract

The portable main-loop adapter is implemented in
`firmware/include/orch_space_control.h` and
`firmware/src/orch_space_control.c`.

- Normal focus: encoder 1 = room, 2 = decay, 3 = damping, 4 = wet.
- SELECT toggles to section-send focus.
- Send focus: encoder 1 = bass, 2 = cello, 3 = viola, 4 = violin.
- Encoder deltas clamp to 0..127; getters return the live value for the
  renderer's footer labels.
- Focus changes do not clear the delay memory or reset room settings.
- The adapter only holds a pointer to the one shared reverb instance; it
  allocates no audio memory and does not render or draw.

This is a portable control contract with host tests. It is not yet connected
to the FM1 physical button/encoder scan loop or the native LCD renderer.
