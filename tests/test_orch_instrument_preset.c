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
    /* Reapplying the same instrument is harmless, but switching a sounding
     * score part to another instrument must wait for its release tail. */
    assert(orch_preset_apply(&engine, 3u, ORCH_PRESET_CELLO));
    assert(!orch_preset_apply(&engine, 3u, ORCH_PRESET_TRUMPET));
    assert(engine.part_family[3] == ORCH_FAMILY_STRINGS);
    assert(engine.part_model_profile[3] == ORCH_STRING_PROFILE_CELLO);
    assert(engine.voices[0].note_id == 88u);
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
    /* Woodwind and brass register seams now use a cached second scan. */
    assert(orch_preset_note_on(&engine, 501u, 48u, 100u, 1u, ORCH_PRESET_FLUTE));
    assert(engine.voices[0].wave_table != 0);
    assert(engine.voices[0].wave_table_secondary != 0);
    assert(engine.voices[0].wave_table_mix > 0u);
    orch_engine_init(&engine);
    assert(orch_preset_note_on(&engine, 502u, 60u, 100u, 1u, ORCH_PRESET_TRUMPET));
    assert(engine.voices[0].wave_table != 0);
    assert(engine.voices[0].wave_table_secondary != 0);
    assert(engine.voices[0].wave_table_mix > 0u);
    orch_engine_init(&engine);
    assert(orch_preset_note_on(&engine, 503u, 65u, 100u, 1u, ORCH_PRESET_TUBA));
    assert(engine.voices[0].wave_table != 0);
    assert(engine.voices[0].wave_table_secondary == 0);
    orch_engine_all_notes_off(&engine, 1u);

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
        event.pitch = 54u; /* below trumpet's configured low register */
        event.duration_frames = 1000u;
        assert(!orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.duration_frames == 1000u);
        event.type = ORCH_EVENT_NOTE_OFF;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.pitch == 54u && event.duration_frames == 1000u);
        event.type = ORCH_EVENT_NOTE_ON;
        event.pitch = 60u;

        /* Long-running sequence durations must scale without 32-bit overflow. */
        event.duration_frames = UINT32_MAX;
        event.duration_ticks = UINT32_MAX;
        assert(orch_preset_prepare_event(&event, ORCH_PRESET_TRUMPET));
        assert(event.duration_frames == 3521873181u);
        assert(event.duration_ticks == 3521873181u);
        assert(!orch_preset_prepare_event(&event, ORCH_PRESET_COUNT));
    }

    {
        uint8_t id;
        for (id = 0u; id < (uint8_t)ORCH_PRESET_COUNT; ++id) {
            const orch_instrument_phrase_profile_t *profile =
                orch_preset_phrase_profile((orch_preset_id_t)id);
            assert(profile);
            assert(profile->sequence_velocity <= 127u && profile->arp_velocity <= 127u);
            assert(profile->sequence_gate <= 100u && profile->arp_gate <= 100u);
            assert(profile->arp_order[0] < 4u && profile->arp_order[1] < 4u &&
                   profile->arp_order[2] < 4u && profile->arp_order[3] < 4u);
            assert(profile->octave_lift[0] <= 1u && profile->octave_lift[1] <= 1u &&
                   profile->octave_lift[2] <= 1u && profile->octave_lift[3] <= 1u);
        }
        assert(!orch_preset_phrase_profile(ORCH_PRESET_COUNT));
        {
            orch_event_t accent = {0};
            accent.type = ORCH_EVENT_NOTE_ON;
            accent.velocity = 100u;
            accent.articulation = ORCH_ARTICULATION_LEGATO;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_FRENCH_HORN));
            assert(accent.velocity == 104u);
            assert(accent.articulation == ORCH_ARTICULATION_MARCATO);
            accent.velocity = 100u;
            accent.articulation = ORCH_ARTICULATION_LEGATO;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_TRUMPET));
            assert(accent.velocity == 110u);
            assert(accent.articulation == ORCH_ARTICULATION_MARCATO);
            accent.velocity = 100u;
            accent.articulation = ORCH_ARTICULATION_LEGATO;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_TROMBONE));
            assert(accent.velocity == 107u);
            assert(accent.articulation == ORCH_ARTICULATION_MARCATO);
            accent.velocity = 100u;
            accent.articulation = ORCH_ARTICULATION_LEGATO;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_TUBA));
            assert(accent.velocity == 103u);
            assert(accent.articulation == ORCH_ARTICULATION_MARCATO);
            accent.velocity = 100u;
            accent.articulation = ORCH_ARTICULATION_LEGATO;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_VIOLIN));
            assert(accent.velocity == 100u);
            assert(accent.articulation == ORCH_ARTICULATION_LEGATO);
            accent.velocity = 127u;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_TRUMPET));
            assert(accent.velocity == 127u);
            accent.type = ORCH_EVENT_NOTE_OFF;
            accent.velocity = 100u;
            assert(orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_TRUMPET));
            assert(accent.velocity == 100u);
            assert(!orch_preset_apply_downbeat_accent(&accent, ORCH_PRESET_COUNT));
        }
        {
            orch_event_t shaped = {0}, release = {0};
            shaped.type = ORCH_EVENT_NOTE_ON;
            shaped.source = ORCH_EVENT_SOURCE_ARP;
            shaped.part = 0u; shaped.pitch = 72u; shaped.velocity = 100u;
            shaped.duration_frames = 1000u; shaped.duration_ticks = 100u;
            assert(orch_preset_shape_phrase_event(&shaped, ORCH_PRESET_TRUMPET, 0u));
            assert(shaped.velocity == 121u && shaped.duration_frames == 760u);
            release = shaped; release.type = ORCH_EVENT_NOTE_OFF;
            release.duration_frames = 123u; release.duration_ticks = 12u;
            assert(orch_preset_shape_phrase_event(&release, ORCH_PRESET_TRUMPET, 1u));
            assert(release.duration_frames == 123u && release.duration_ticks == 12u);
            assert(!orch_preset_shape_phrase_event(&shaped, ORCH_PRESET_COUNT, 0u));
        }
    }
    assert(!orch_preset_apply_tonnetz_range(&config, 4u, ORCH_PRESET_VIOLIN));
    assert(!orch_preset_apply_tonnetz_range(&config, 0u, ORCH_PRESET_COUNT));
    puts("ORCH presets: role, register, articulation and phrase tables: ok");
    return 0;
}
