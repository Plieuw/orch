/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "orch_conductor.h"

int main(void)
{
    orch_conductor_config_t config;
    orch_conductor_state_t state;
    orch_conductor_cue_t cue;
    orch_event_t event = {0};
    uint8_t start, middle, end, timbre_start, timbre_middle;

    orch_conductor_config_init(&config);
    orch_conductor_init(&state);
    orch_conductor_update(&state, &config, 0u, &cue);
    assert(cue.downbeat == 1u && cue.beat_pulse == 1u);
    assert(cue.bar_index == 0u && cue.phrase_phase == 0u);
    start = cue.dynamics;
    timbre_start = cue.timbre;
    assert(timbre_start >= 48u && timbre_start <= 50u);

    orch_conductor_update(&state, &config, 8u * 96u, &cue);
    middle = cue.dynamics;
    timbre_middle = cue.timbre;
    assert(cue.bar_index == 2u);
    assert(cue.phrase_phase >= 63u && cue.phrase_phase <= 64u);
    assert(middle > start);
    assert(timbre_middle > timbre_start);

    orch_conductor_update(&state, &config, 16u * 96u, &cue);
    end = cue.dynamics;
    assert(cue.phrase_phase == 0u && end == start);
    assert(cue.timbre == timbre_start);
    assert(cue.downbeat == 1u);

    config.section_expression[1] = 73u;
    orch_conductor_update(&state, &config, 8u * 96u, &cue);
    assert(cue.expression[1] == (uint8_t)((73u * cue.dynamics) / 127u));
    assert(cue.expression[0] == cue.dynamics);

    event.type = ORCH_EVENT_NOTE_ON;
    event.pitch = 64u;
    event.velocity = 100u;
    event.target_frame = 12345u;
    event.note_id = 77u;
    orch_conductor_apply_event(&cue, &event);
    assert(event.velocity == 100u);
    assert(event.pitch == 64u && event.target_frame == 12345u);
    assert(event.note_id == 77u);

    event.type = ORCH_EVENT_NOTE_OFF;
    event.velocity = 55u;
    orch_conductor_apply_event(&cue, &event);
    assert(event.velocity == 55u);

    puts("ORCH conductor: phrase arc, beat/bar cues, section expression and event integrity: ok");
    return 0;
}
