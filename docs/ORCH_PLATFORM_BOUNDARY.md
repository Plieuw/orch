# ORCH platform boundary and CHUA removal

Status: integration contract for the FM1 firmware. This document distinguishes the reusable FM1 platform from the HAWK CHUA instrument. It is not a claim that the final target firmware has been built or tested on hardware.

## Decision

ORCH is the only musical instrument engine in the finished firmware. HAWK CHUA is not a second sound engine, preset bank, UI personality, or fallback instrument.

The FM1 platform remains. In particular, MIDI and Bluetooth LE MIDI are required features, not optional legacy baggage.

## Keep: FM1 platform services

The following services are required and must not be deleted during cleanup:

- **USB-MIDI:** input and output, including channel routing and clock.
- **TRS/DIN MIDI:** input and output where supported by the selected FM1 platform build.
- **Bluetooth LE MIDI:** use the M-VAVE FM1 Open SDK MIDI ports. Preserve the SDK MIDI receive callback, ready-port checks, and send path.
- **MIDI event bridge:** bounded queues between the SDK/control task and the audio callback; overflow must release held notes safely.
- **MIDI clock and transport:** Start, Continue, Stop, Clock, Song Position where supported.
- **MIDI CC:** expression (CC11), breath/excitation (CC2), sustain and all-notes-off handling.
- **FM1 hardware:** audio codec/I2S, panel scan, keys, encoders, LEDs, LCD, battery/power status.
- **Flash and update/recovery:** retain the supported FM1 installer and recovery route.
- **Audio callback and SDK scheduling:** retain bounded, allocation-free audio rendering and safe flash-write/audio exclusion.
- **ORCH UI:** six musical pages plus the existing MIDI/GLO platform page.

The current FM1 Open route is the relevant BLE-capable platform. Its `open/app/hc_midi.c` hands USB, TRS/DIN and Bluetooth LE MIDI to the common MIDI event queue. Do not replace this with the bare-metal `firmware/src/usb.c` + `midi_uart.c` route and then claim BLE support: that route exposes USB and TRS MIDI, not the SDK's BLE port.

## Remove from the finished ORCH instrument

These HAWK CHUA instrument features are not part of ORCH and should be excluded from the ORCH build once dependency checks confirm they are unreachable:

- Chua-circuit oscillator solver, attractor trace and CHUA-specific tables.
- Legacy noise-program bank and its parameter model.
- Legacy synth voice engine and synth-only modulation/LPG behavior.
- Legacy resonator/shimmer/tape/FREE-EG effect engines. ORCH has one shared orchestral reverb layer; do not retain a parallel CHUA FX rack.
- CHUA-specific preset catalogue and preset interpretation.
- CHUA-specific pages, plots, visualizers, labels and splash branding.
- CHUA-only remote editor/SysEx commands and synth parameter handlers, unless a command is explicitly reused for ORCH scene or MIDI control.

Do not delete a file merely because its name begins with `hc_` or `felucca_`. Some files are platform adapters or the current SDK hand-over.

## Shared code: port or isolate, do not blindly delete

Some source files currently contain both platform glue and legacy instrument logic. They require a split:

| Source / subsystem | Required ORCH use | Cleanup rule |
|---|---|---|
| `open/app/hc_midi.c` | USB, TRS and BLE MIDI bridge | Keep; rename only after all SDK references are updated |
| `open/app/hc_panel.h`, `app/board/*` | FM1 keys, buttons, encoders, LEDs | Keep hardware contract; remove only unused CHUA semantics |
| `open/app/hc_sdk.c` | SDK hooks, control task, audio/update coordination | Keep hooks required by FM1 Open; remove only unused instrument callbacks |
| `firmware/src/keys.c` | Physical keyboard, MIDI note/CC/clock parsing | Split generic MIDI/key routing from legacy synth ownership; route notes only to ORCH |
| `firmware/src/synth.c` | Currently contains the ORCH note/render bridge as well as CHUA DSP | Extract the ORCH bridge, then exclude the CHUA solver and legacy DSP |
| `firmware/src/ui.c` | Some shared input/preset/LED plumbing currently coexists with CHUA UI | Keep only ORCH UI dispatch and shared platform input; exclude CHUA drawings and preset logic |
| `open/app/hc_store.c`, `hc_data.c` | ORCH settings/runtime payload and safe update | Keep; remove CHUA-specific record formats only after migration is defined |
| FM1 Open audio output | Codec and SDK audio path | Keep; remove only unused legacy audio processing |

## Build profile

The supported ORCH build should use the FM1 Open SDK path so BLE MIDI remains available. The bare-metal Felucca build may remain as a development/reference path, but it is not the BLE-capable release target.

Required build properties:

- ORCH engine enabled; no CHUA fallback instrument.
- USB-MIDI and BLE-MIDI receive and transmit enabled.
- TRS/DIN MIDI enabled through the SDK.
- MIDI clock and transport forwarded to the ORCH conductor/sequence scheduler.
- No CHUA DSP, preset bank or FX chain linked into the final image.
- No USB CDC console or USB audio feature unless separately justified by an ORCH requirement.
- No heap allocation or unbounded work in the audio callback.

## Cleanup order

1. Keep the current FM1 Open SDK MIDI bridge intact and add explicit tests for all three MIDI sources and output ports.
2. Extract the ORCH note/render bridge from `synth.c` into an ORCH-owned adapter.
3. Make `keys.c` a platform MIDI/key adapter with no CHUA synth ownership or legacy ARP routing.
4. Route MIDI clock, Start/Stop and CC directly into the ORCH conductor/sequence API.
5. Compile the CHUA oscillator, noise bank, legacy effects and their tables out of the ORCH build.
6. Replace CHUA UI/preset dispatch with the six-page ORCH UI and versioned ORCH scenes; preserve the physical FM1 controls.
7. Inspect the final link map and size report, then run host tests, FM1 Open build and hardware tests.

## Acceptance checks

- A USB-MIDI keyboard can play ORCH and receive MIDI output.
- A TRS/DIN MIDI device can play ORCH and receive MIDI output.
- A BLE-MIDI device can play ORCH and receive MIDI output.
- Note-off, CC11, CC2, sustain, all-notes-off and MIDI clock work on every supported input.
- Disconnect/reconnect and queue overflow cannot leave stuck notes.
- No CHUA oscillator, noise-bank or legacy FX symbols are present in the ORCH final link map.
- The six ORCH pages and GLO/MIDI page remain reachable; no CHUA page is exposed.
- The final firmware is built and tested on the actual FM1 before it is described as hardware-ready.
