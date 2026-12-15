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
    for (i = 0u; i < ORCH_MAX_PARTS; ++i) {
        p->part_section[i] = (uint8_t)(i / 2u);
        p->part_player_first[i] = (uint8_t)(i * 4u);
        p->part_player_count[i] = 4u;
    }
}

int orch_performance_set_part_section(orch_performance_t *p,
                                      uint8_t part, uint8_t section)
{
    if (!p || part >= ORCH_MAX_PARTS || section >= ORCH_CONDUCTOR_SECTIONS)
        return 0;
    p->part_section[part] = section;
    return 1;
}


int orch_performance_set_part_players(orch_performance_t *p, uint8_t part,
                                      uint8_t first, uint8_t count)
{
    uint8_t i;
    uint16_t player, end = (uint16_t)first + count;
    if (!p || part >= ORCH_MAX_PARTS || !count ||
        end > ORCH_PERFORMANCE_PLAYERS) return 0;
    for (i = 0u; i < ORCH_MAX_PARTS; ++i) {
        uint16_t other_first, other_end;
        if (i == part) continue;
        other_first = p->part_player_first[i];
        other_end = other_first + p->part_player_count[i];
        if ((uint16_t)first < other_end && end > other_first) return 0;
    }
    for (player = first; player < end; ++player)
        if (p->player_active[player]) return 0;
    p->part_player_first[part] = first;
    p->part_player_count[part] = count;
    p->player_cursor[part] = 0u;
    return 1;
}

int orch_performance_assign_player_event(orch_performance_t *p,
                                         orch_event_t *event)
{
    uint8_t i, count, first;
    if (!p || !event || event->part >= ORCH_MAX_PARTS || !event->note_id)
        return 0;
    event->section = p->part_section[event->part];
    if (event->type == ORCH_EVENT_NOTE_ON) {
        first = p->part_player_first[event->part];
        count = p->part_player_count[event->part];
        if (!count) return 0;
        for (i = 0u; i < ORCH_PERFORMANCE_PLAYERS; ++i)
            if (p->player_active[i] && p->player_note_id[i] == event->note_id) {
                ++p->rejected_player_events;
                return 0;
            }
        for (i = 0u; i < count; ++i) {
            uint8_t offset = (uint8_t)((p->player_cursor[event->part] + i) % count);
            uint8_t player = (uint8_t)(first + offset);
            if (!p->player_active[player]) {
                p->player_active[player] = 1u;
                p->player_part[player] = event->part;
                p->player_note_id[player] = event->note_id;
                p->player_cursor[event->part] = (uint8_t)((offset + 1u) % count);
                event->player = player;
                return 1;
            }
        }
        ++p->rejected_player_events;
        return 0;
    }
    if (event->type == ORCH_EVENT_NOTE_OFF) {
        for (i = 0u; i < ORCH_PERFORMANCE_PLAYERS; ++i) {
            if (p->player_active[i] && p->player_note_id[i] == event->note_id &&
                p->player_part[i] == event->part) {
                event->player = i;
                p->player_active[i] = 0u;
                p->player_note_id[i] = 0u;
                return 1;
            }
        }
        ++p->rejected_player_events;
        return 0;
    }
    return 0;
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
