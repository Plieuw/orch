/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_transport.h"
#include <string.h>

#define ORCH_TRANSPORT_CHORD_EVENTS 4u
#define ORCH_TRANSPORT_ARP_EVENTS (ORCH_ARP_PATTERN_MAX_STEPS * 2u)

void orch_transport_init(orch_transport_t *t,
                         orch_tonnetz_config_t *tc,
                         orch_tonnetz_state_t *ts,
                         orch_arp_pattern_config_t *ac,
                         orch_arp_pattern_state_t *as,
                         orch_scheduler_t *scheduler)
{
    if (!t) return;
    memset(t, 0, sizeof(*t));
    t->tonnetz_config = tc;
    t->tonnetz_state = ts;
    t->arp_config = ac;
    t->arp_state = as;
    t->scheduler = scheduler;
    t->arp_steps_per_chord = 4u;
}

void orch_transport_set_sequence_running(orch_transport_t *t, uint8_t running)
{
    if (t) t->sequence_running = (uint8_t)(running != 0u);
}

void orch_transport_set_arp_running(orch_transport_t *t, uint8_t running)
{
    if (!t) return;
    running = (uint8_t)(running != 0u);
    if (running && !t->arp_running && t->arp_state)
        orch_arp_pattern_init(t->arp_state);
    t->arp_running = running;
}

void orch_transport_set_arp_steps_per_chord(orch_transport_t *t,
                                            uint8_t steps)
{
    if (!t) return;
    if (steps < 1u) steps = 1u;
    if (steps > ORCH_ARP_PATTERN_MAX_STEPS)
        steps = ORCH_ARP_PATTERN_MAX_STEPS;
    t->arp_steps_per_chord = steps;
}

int orch_transport_submit_chord(orch_transport_t *t,
                                const orch_event_t *chord, uint8_t count,
                                uint32_t frame, uint32_t tick)
{
    orch_event_t generated[ORCH_TRANSPORT_ARP_EVENTS];
    orch_arp_pattern_state_t saved_state;
    uint8_t i, n;
    if (!t || !t->scheduler || !chord || !count ||
        count > ORCH_TRANSPORT_CHORD_EVENTS) return 0;
    for (i = 0u; i < count; ++i)
        if (chord[i].type != ORCH_EVENT_NOTE_ON) return 0;

    if (!t->arp_running)
        return orch_scheduler_enqueue(t->scheduler, chord, count);

    if (!t->arp_config || !t->arp_state) return 0;
    saved_state = *t->arp_state;
    n = orch_arp_pattern_generate(t->arp_state, t->arp_config, chord, count,
                                  frame, tick, t->arp_steps_per_chord,
                                  generated, ORCH_TRANSPORT_ARP_EVENTS);
    if (!n || !orch_scheduler_enqueue(t->scheduler, generated, n)) {
        *t->arp_state = saved_state;
        ++t->rejected_batches;
        return 0;
    }
    ++t->arp_chords;
    return 1;
}

int orch_transport_sequence_step(orch_transport_t *t,
                                 uint32_t frame, uint32_t tick,
                                 uint32_t step_frames, uint32_t step_ticks)
{
    orch_event_t chord[ORCH_TRANSPORT_CHORD_EVENTS];
    orch_tonnetz_state_t saved_state;
    uint8_t n;
    if (!t || !t->sequence_running || !t->tonnetz_config ||
        !t->tonnetz_state || !t->scheduler) return 0;

    saved_state = *t->tonnetz_state;
    n = orch_tonnetz_next_step(t->tonnetz_state, t->tonnetz_config,
                               frame, tick, step_frames, step_ticks,
                               chord, ORCH_TRANSPORT_CHORD_EVENTS);
    if (!n) return 0;
    if (!orch_transport_submit_chord(t, chord, n, frame, tick)) {
        *t->tonnetz_state = saved_state;
        ++t->rejected_batches;
        return 0;
    }
    ++t->sequence_steps;
    return 1;
}
