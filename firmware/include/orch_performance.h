/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_PERFORMANCE_H
#define ORCH_PERFORMANCE_H

#include <stdint.h>
#include "orch_conductor.h"
#include "orch_engine.h"

typedef struct {
    orch_conductor_config_t conductor;
    orch_conductor_state_t conductor_state;
    uint8_t part_section[ORCH_MAX_PARTS];
    uint8_t last_expression[ORCH_CONDUCTOR_SECTIONS];
    uint8_t expression_initialized;
} orch_performance_t;

/* Default map: parts 0-1 strings, 2-3 winds, 4-5 brass, 6-7 percussion. */
void orch_performance_init(orch_performance_t *performance);
int orch_performance_set_part_section(orch_performance_t *performance,
                                      uint8_t part, uint8_t section);
void orch_performance_update(orch_performance_t *performance,
                             orch_engine_t *engine, uint32_t musical_tick,
                             orch_conductor_cue_t *cue);
/* Call exactly once for each newly-created event before it enters the scheduler. */
int orch_performance_prepare_event(const orch_performance_t *performance,
                                   const orch_conductor_cue_t *cue,
                                   orch_event_t *event);

#endif
