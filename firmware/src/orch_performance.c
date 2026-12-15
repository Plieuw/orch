/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_performance.h"
#include <string.h>

void orch_performance_init(orch_performance_t *p)
{
    uint8_t i;
    if (!p) return;
    memset(p, 0, sizeof(*p));
    orch_conductor_config_init(&p->conductor);
    orch_conductor_init(&p->conductor_state);
    for (i = 0u; i < ORCH_MAX_PARTS; ++i)
        p->part_section[i] = (uint8_t)(i / 2u);
}

int orch_performance_set_part_section(orch_performance_t *p,
                                      uint8_t part, uint8_t section)
{
    if (!p || part >= ORCH_MAX_PARTS || section >= ORCH_CONDUCTOR_SECTIONS)
        return 0;
    p->part_section[part] = section;
    return 1;
}

void orch_performance_update(orch_performance_t *p, orch_engine_t *e,
                             uint32_t tick, orch_conductor_cue_t *cue)
{
    uint8_t section, part;
    if (!p || !e || !cue) return;
    orch_conductor_update(&p->conductor_state, &p->conductor, tick, cue);
    /* Keep section identity identical in performance control and audio routing. */
    for (part = 0u; part < ORCH_MAX_PARTS; ++part)
        (void)orch_engine_set_part_section(e, part, p->part_section[part]);
    for (section = 0u; section < ORCH_CONDUCTOR_SECTIONS; ++section) {
        uint8_t value = cue->expression[section];
        if (!p->expression_initialized ||
            p->last_expression[section] != value) {
            for (part = 0u; part < ORCH_MAX_PARTS; ++part) {
                if (p->part_section[part] == section)
                    orch_engine_control_change(e, part, 11u, value);
            }
            p->last_expression[section] = value;
        }
    }
    p->expression_initialized = 1u;
}

int orch_performance_prepare_event(const orch_performance_t *p,
                                   const orch_conductor_cue_t *cue,
                                   orch_event_t *event)
{
    if (!p || !cue || !event || event->part >= ORCH_MAX_PARTS)
        return 0;
    event->section = p->part_section[event->part];
    orch_conductor_apply_event(cue, event);
    return 1;
}
