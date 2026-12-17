/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "orch_instrument_preset.h"

int main(void)
{
    orch_tonnetz_config_t config;
    orch_engine_t engine;
    const orch_instrument_preset_t *p;
    orch_tonnetz_config_init(&config);
    orch_engine_init(&engine);

    p = orch_preset_get(ORCH_PRESET_VIOLIN);
    assert(p && p->role == ORCH_ROLE_UPPER_MELODY);
    assert(p->range_low == 55u && p->range_high == 96u);
    assert(orch_preset_apply_tonnetz_range(&config, 3u, ORCH_PRESET_VIOLIN));
    assert(config.lane_low[3] == 55u && config.lane_high[3] == 96u);
    assert(config.lane_center[3] == 74u);
    assert(config.lane_role[3] == ORCH_ROLE_UPPER_MELODY);
    assert(orch_preset_route_tonnetz_lane(&config, 3u, 6u, ORCH_PRESET_VIOLIN));
    assert(config.lane_part[3] == 6u && config.lane_low[3] == 55u);
    assert(!orch_preset_route_tonnetz_lane(&config, 3u, 8u, ORCH_PRESET_CELLO));
    assert(config.lane_part[3] == 6u && config.lane_low[3] == 55u);

    assert(p->model_profile == ORCH_STRING_PROFILE_VIOLIN);
    p = orch_preset_get(ORCH_PRESET_VIOLA);
    assert(p && p->role == ORCH_ROLE_INNER_HARMONY);
    assert(p->model_profile == ORCH_STRING_PROFILE_VIOLA);
    assert(orch_preset_apply_tonnetz_range(&config, 2u, ORCH_PRESET_VIOLA));
    assert(config.lane_low[2] == 48u && config.lane_high[2] == 84u);
    assert(config.lane_role[2] == ORCH_ROLE_INNER_HARMONY);

    p = orch_preset_get(ORCH_PRESET_CELLO);
    assert(p && p->role == ORCH_ROLE_COUNTERLINE);
    assert(p->model_profile == ORCH_STRING_PROFILE_CELLO);
    assert(orch_preset_apply(&engine, 3u, ORCH_PRESET_CELLO));
    assert(engine.part_model_profile[3] == ORCH_STRING_PROFILE_CELLO);
    assert(orch_engine_note_on(&engine, 88u, 48u, 100u, 3u, ORCH_FAMILY_STRINGS));
    assert(engine.voices[0].wave_table != 0);
    assert(orch_preset_apply_tonnetz_range(&config, 1u, ORCH_PRESET_CELLO));
    assert(config.lane_low[1] == 36u && config.lane_high[1] == 72u);
    assert(config.lane_role[1] == ORCH_ROLE_COUNTERLINE);

    p = orch_preset_get(ORCH_PRESET_CONTRABASS);
    assert(p && p->role == ORCH_ROLE_LOW_FOUNDATION);
    assert(p->model_profile == ORCH_STRING_PROFILE_CONTRABASS);
    assert(orch_preset_apply_tonnetz_range(&config, 0u, ORCH_PRESET_CONTRABASS));
    assert(config.lane_low[0] == 28u && config.lane_high[0] == 60u);
    assert(config.lane_role[0] == ORCH_ROLE_LOW_FOUNDATION);

    p = orch_preset_get(ORCH_PRESET_FLUTE);
    assert(p && p->model_profile == ORCH_WIND_PROFILE_FLUTE);
    p = orch_preset_get(ORCH_PRESET_OBOE);
    assert(p && p->model_profile == ORCH_WIND_PROFILE_OBOE);
    p = orch_preset_get(ORCH_PRESET_TRUMPET);
    assert(p && p->model_profile == ORCH_BRASS_PROFILE_TRUMPET);
    p = orch_preset_get(ORCH_PRESET_TIMPANI);
    assert(p && p->model_profile == ORCH_PERCUSSION_PROFILE_TIMPANI);
    p = orch_preset_get(ORCH_PRESET_BASS_DRUM);
    assert(p && p->family == ORCH_FAMILY_PERCUSSION);
    assert(p->model_profile == ORCH_PERCUSSION_PROFILE_BASS_DRUM);
    p = orch_preset_get(ORCH_PRESET_SUSPENDED_CYMBAL);
    assert(p && p->model_profile == ORCH_PERCUSSION_PROFILE_CYMBAL);
    p = orch_preset_get(ORCH_PRESET_ORCHESTRAL_TRIANGLE);
    assert(p && p->model_profile == ORCH_PERCUSSION_PROFILE_TRIANGLE);

    {
        orch_event_t event = {0};
        event.type = ORCH_EVENT_NOTE_ON;
        event.part = 0u;
        event.pitch = 60u;
        event.duration_frames = 1000u;
        event.duration_ticks = 100u;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_PIZZICATO_STRINGS));
        assert(event.articulation == ORCH_ARTICULATION_PIZZICATO);
        assert(event.duration_frames == 550u && event.duration_ticks == 55u);
        event.type = ORCH_EVENT_NOTE_OFF;
        event.duration_frames = 123u;
        event.duration_ticks = 12u;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_PIZZICATO_STRINGS));
        assert(event.duration_frames == 123u && event.duration_ticks == 12u);
        event.type = ORCH_EVENT_NOTE_ON;
        event.duration_frames = 1000u;
        event.duration_ticks = 100u;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.articulation == ORCH_ARTICULATION_MARCATO);
        assert(event.duration_frames == 820u && event.duration_ticks == 82u);

        /* Long-running sequence durations must scale without 32-bit overflow. */
        event.duration_frames = UINT32_MAX;
        event.duration_ticks = UINT32_MAX;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.duration_frames == 3521873181u);
        assert(event.duration_ticks == 3521873181u);
        event.pitch = 100u;
        assert(!orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        event.type = ORCH_EVENT_NOTE_OFF;
        event.pitch = 127u;
        event.note_id = 1234u;
        event.duration_frames = 987u;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.note_id == 1234u && event.pitch == 127u &&
               event.duration_frames == 987u);
        assert(!orch_preset_prepare_event(&event, ORCH_PRESET_COUNT));
    }
    assert(!orch_preset_apply_tonnetz_range(&config, 4u, ORCH_PRESET_VIOLIN));
    assert(!orch_preset_apply_tonnetz_range(&config, 0u, ORCH_PRESET_COUNT));
    puts("ORCH presets: role, register and articulation mapping: ok");
    return 0;
}
