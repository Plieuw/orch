/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "orch_performance.h"

int main(void)
{
    orch_performance_t performance;
    orch_engine_t engine;
    orch_conductor_cue_t cue;
    orch_event_t event = {0};

    orch_engine_init(&engine);
    orch_performance_init(&performance);

    assert(orch_performance_set_part_section(&performance, 0u, 0u));
    assert(orch_performance_set_part_section(&performance, 1u, 0u));
    assert(orch_performance_set_part_section(&performance, 2u, 1u));
    assert(!orch_performance_set_part_section(&performance, 2u, 4u));

    assert(orch_engine_note_on(&engine, 10u, 60u, 100u, 0u,
                               ORCH_FAMILY_STRINGS));
    assert(orch_engine_note_on(&engine, 11u, 64u, 100u, 2u,
                               ORCH_FAMILY_WOODWINDS));

    performance.conductor.section_expression[0] = 81u;
    performance.conductor.section_expression[1] = 55u;
    orch_performance_update(&performance, &engine, 0u, &cue);
    assert(engine.part_section[0] == 0u);
    assert(engine.part_section[2] == 1u);
    assert(engine.part_expression[0] == 81u);
    assert(engine.part_expression[1] == 81u);
    assert(engine.part_expression[2] == 55u);
    assert(engine.voices[0].expression == 81u);
    assert(engine.voices[1].expression == 55u);

    event.type = ORCH_EVENT_NOTE_ON;
    event.part = 2u;
    event.pitch = 67u;
    event.velocity = 100u;
    event.target_frame = 1234u;
    event.note_id = 88u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.section == 1u);
    assert(event.velocity <= 100u);
    assert(event.pitch == 67u && event.target_frame == 1234u);
    assert(event.note_id == 88u);

    event.type = ORCH_EVENT_NOTE_OFF;
    event.velocity = 47u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.velocity == 47u);

    event.part = ORCH_MAX_PARTS;
    assert(!orch_performance_prepare_event(&performance, &cue, &event));

    puts("ORCH performance adapter: conductor to part CC11 and event dynamics: ok");
    return 0;
}
