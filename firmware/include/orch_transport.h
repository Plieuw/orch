/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_TRANSPORT_H
#define ORCH_TRANSPORT_H

#include <stdint.h>
#include "orch_tonnetz.h"
#include "orch_arp_pattern.h"
#include "orch_scheduler.h"

/*
 * Portable main/control-loop bridge between the Tonnetz sequence, chord ARP
 * and bounded event scheduler. It owns no audio memory and performs no DSP.
 *
 * SEQ owns harmony and step progression. ARP owns traversal of the current
 * chord. Either transport can run without the other; when both run, ARP
 * consumes each newly generated Tonnetz chord. External MIDI chords can also
 * be submitted to a running ARP while SEQ is stopped.
 */
typedef struct {
    orch_tonnetz_config_t *tonnetz_config;
    orch_tonnetz_state_t *tonnetz_state;
    orch_arp_pattern_config_t *arp_config;
    orch_arp_pattern_state_t *arp_state;
    orch_scheduler_t *scheduler;
    uint8_t sequence_running;
    uint8_t arp_running;
    uint8_t arp_steps_per_chord;
    uint32_t sequence_steps;
    uint32_t arp_chords;
    uint32_t rejected_batches;
} orch_transport_t;

void orch_transport_init(orch_transport_t *transport,
                         orch_tonnetz_config_t *tonnetz_config,
                         orch_tonnetz_state_t *tonnetz_state,
                         orch_arp_pattern_config_t *arp_config,
                         orch_arp_pattern_state_t *arp_state,
                         orch_scheduler_t *scheduler);
void orch_transport_set_sequence_running(orch_transport_t *transport,
                                         uint8_t running);
void orch_transport_set_arp_running(orch_transport_t *transport,
                                    uint8_t running);
/* Number of ARP notes emitted from each new chord, clamped to 1..16. */
void orch_transport_set_arp_steps_per_chord(orch_transport_t *transport,
                                            uint8_t steps);

/* Called by the shared musical clock once per SEQ step. */
int orch_transport_sequence_step(orch_transport_t *transport,
                                 uint32_t frame, uint32_t tick,
                                 uint32_t step_frames, uint32_t step_ticks);
/*
 * Submit a current held/input chord. With ARP running it is traversed by the
 * ARP pattern; otherwise the original NOTE_ON events pass through unchanged.
 * The caller supplies NOTE_ON events only (1..4 notes).
 */
int orch_transport_submit_chord(orch_transport_t *transport,
                                const orch_event_t *chord, uint8_t count,
                                uint32_t frame, uint32_t tick);
#endif
