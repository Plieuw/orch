/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "orch_performance.h"
#include "orch_scheduler.h"
#include <string.h>

int main(void)
{
    orch_performance_t performance;
    orch_engine_t engine;
    orch_conductor_cue_t cue;
    orch_event_t event = {0};

    orch_engine_init(&engine);
    orch_performance_init(&performance);
    performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */

    assert(orch_performance_set_part_section(&performance, 0u, 0u));
    assert(orch_performance_set_part_section(&performance, 1u, 0u));
    assert(orch_performance_set_part_section(&performance, 2u, 1u));
    assert(!orch_performance_set_part_section(&performance, 2u, 4u));
    performance.divisi_route_valid_mask = 0x01u;
    performance.divisi_route_part[0] = 1u;
    performance.divisi_route_phrase[0] = 7u;
    assert(orch_performance_apply_preset(&performance, 0u, ORCH_PRESET_CONTRABASS));
    assert((performance.divisi_route_valid_mask & 0x01u) == 0u);
    assert(performance.divisi_route_part[0] == 0u);
    /* A destination instrument change must invalidate routes from other
       source parts that previously selected this destination. */
    performance.divisi_route_valid_mask = 0x04u;
    performance.divisi_route_part[2] = 0u;
    performance.divisi_route_phrase[2] = 9u;
    assert(orch_performance_set_part_players(&performance, 0u, 0u, 3u));
    assert((performance.divisi_route_valid_mask & 0x04u) == 0u);
    assert(performance.divisi_route_part[2] == 2u);
    assert(!orch_performance_reset_divisi_route(&performance, 8u));
    performance.divisi_route_valid_mask = 0x02u;
    performance.divisi_route_part[1] = 3u;
    assert(!orch_performance_apply_preset(&performance, 1u, ORCH_PRESET_COUNT));
    assert((performance.divisi_route_valid_mask & 0x02u) != 0u);
    assert(performance.part_range_low[0] == 28u);
    assert(performance.part_range_high[0] == 60u);
    assert(performance.part_range_center[0] == 43u);
    assert(performance.part_role[0] == ORCH_ROLE_LOW_FOUNDATION);
    assert(orch_performance_apply_preset(&performance, 1u, ORCH_PRESET_VIOLIN));
    assert(performance.part_family[1] == ORCH_FAMILY_STRINGS);
    assert(orch_performance_apply_preset(&performance, 2u, ORCH_PRESET_FLUTE));
    assert(performance.part_family[2] == ORCH_FAMILY_WOODWINDS);
    assert(orch_performance_apply_preset(&performance, 4u, ORCH_PRESET_TRUMPET));
    assert(performance.part_family[4] == ORCH_FAMILY_BRASS);
    assert(performance.part_range_low[1] == 55u);
    assert(performance.part_range_high[1] == 96u);
    assert(performance.part_range_center[1] == 74u);
    assert(performance.part_role[1] == ORCH_ROLE_UPPER_MELODY);
    assert(!orch_performance_apply_preset(&performance, 1u, ORCH_PRESET_COUNT));
    {
        orch_tonnetz_config_t tonnetz;
        orch_tonnetz_config_init(&tonnetz);
        assert(orch_performance_bind_lane_preset(&performance, &tonnetz, 0u,
                                                  0u, ORCH_PRESET_CONTRABASS));
        assert(tonnetz.lane_part[0] == 0u);
        assert(tonnetz.lane_low[0] == 28u && tonnetz.lane_high[0] == 60u);
        assert(tonnetz.lane_center[0] == 43u);
        assert(tonnetz.lane_role[0] == ORCH_ROLE_LOW_FOUNDATION);
        assert(performance.part_range_low[0] == tonnetz.lane_low[0]);
        assert(performance.part_range_high[0] == tonnetz.lane_high[0]);
        assert(!orch_performance_bind_lane_preset(&performance, &tonnetz, 4u,
                                                   0u, ORCH_PRESET_CONTRABASS));
        assert(!orch_performance_bind_lane_preset(&performance, &tonnetz, 0u,
                                                   8u, ORCH_PRESET_CONTRABASS));
        assert(!orch_performance_bind_lane_preset(&performance, &tonnetz, 0u,
                                                   0u, ORCH_PRESET_COUNT));
    }



    assert(orch_engine_note_on(&engine, 10u, 60u, 100u, 0u,
                               ORCH_FAMILY_STRINGS));
    assert(orch_engine_note_on(&engine, 11u, 64u, 100u, 2u,
                               ORCH_FAMILY_WOODWINDS));

    performance.conductor.section_expression[0] = 81u;
    performance.conductor.section_expression[1] = 55u;
    orch_performance_update(&performance, &engine, 0u, &cue);
    assert(engine.part_section[0] == 0u);
    assert(engine.part_section[2] == 1u);
    assert(engine.part_expression[0] == cue.expression[0]);
    assert(engine.part_expression[1] == cue.expression[0]);
    assert(engine.part_expression[2] == cue.expression[1]);
    assert(engine.part_timbre[0] == cue.timbre);
    assert(engine.part_timbre[2] == cue.timbre);
    assert(engine.voices[0].expression == cue.expression[0]);
    assert(engine.voices[1].expression == cue.expression[1]);
    assert(performance.last_cue.musical_tick == cue.musical_tick);
    assert(performance.last_cue.phrase_phase == cue.phrase_phase);
    assert(performance.last_cue.downbeat == cue.downbeat);
    assert(performance.last_cue.beat_pulse == cue.beat_pulse);

    event.type = ORCH_EVENT_NOTE_ON;
    event.part = 2u;
    event.pitch = 67u;
    event.velocity = 100u;
    event.target_frame = 1234u;
    event.note_id = 88u;
    event.duration_frames = 1000u;
    event.duration_ticks = 100u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.section == 1u);
    assert(event.velocity <= 100u);
    assert(event.pitch == 67u && event.target_frame == 1234u);
    assert(event.note_id == 88u);

    /* Woodwinds receive a phrase-edge release; NOTE_OFF remains untouched. */
    cue.phrase_phase = 127u;
    event.duration_frames = 1000u;
    event.duration_ticks = 100u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.duration_frames == 920u && event.duration_ticks == 92u);

    /* Brass receives a restrained downbeat articulation accent. */
    event.part = 4u;
    event.velocity = 100u;
    event.duration_frames = 1000u;
    cue.phrase_phase = 0u;
    cue.downbeat = 1u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.velocity == 106u);

    /* Percussion and note-off are not changed by melodic family shaping. */
    event.source = ORCH_EVENT_SOURCE_PERCUSSION;
    event.velocity = 100u;
    event.duration_frames = 1000u;
    cue.phrase_phase = 127u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.velocity == 100u && event.duration_frames == 1000u);
    event.source = ORCH_EVENT_SOURCE_MIDI;
    event.type = ORCH_EVENT_NOTE_OFF;
    event.velocity = 47u;
    assert(orch_performance_prepare_event(&performance, &cue, &event));
    assert(event.velocity == 47u);

    event.part = ORCH_MAX_PARTS;
    assert(!orch_performance_prepare_event(&performance, &cue, &event));

    /* Four virtual players provide bounded divisi capacity for part zero. */
    {
        orch_scheduler_t scheduler;
        orch_event_t notes[5];
        uint8_t k;
        orch_engine_init(&engine);
        orch_performance_init(&performance);
        performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */
        orch_scheduler_init(&scheduler);
        assert(orch_performance_set_part_players(&performance, 0u, 0u, 4u));
        assert(!orch_performance_set_part_players(&performance, 1u, 0u, 4u));
        assert(orch_performance_set_part_players(&performance, 7u, 28u, 4u));
        memset(notes, 0, sizeof(notes));
        for (k = 0u; k < 5u; ++k) {
            notes[k].type = ORCH_EVENT_NOTE_ON;
            notes[k].part = 0u;
            notes[k].pitch = (uint8_t)(60u + k);
            notes[k].velocity = 100u;
            notes[k].note_id = (uint32_t)(200u + k);
            notes[k].target_frame = 10u;
        }
        assert(orch_scheduler_enqueue(&scheduler, notes, 4u));
        assert(orch_scheduler_dispatch_performance(&scheduler, &engine,
                                                    &performance, 10u, 8u) == 4u);
        assert(orch_engine_active_voices(&engine) == 4u);
        for (k = 0u; k < 4u; ++k)
            assert(engine.voices[k].player == k);
        /* Player identity creates fixed seating spread, not a chorus effect. */
        assert(engine.voices[0].pan == 7u);
        assert(engine.voices[1].pan == 13u);
        assert(engine.voices[2].pan == 19u);
        assert(engine.voices[3].pan == 25u);
        orch_engine_set_part_pan(&engine, 0u, 64u);
        assert(engine.voices[0].pan == 55u);
        assert(engine.voices[1].pan == 61u);
        assert(engine.voices[2].pan == 67u);
        assert(engine.voices[3].pan == 73u);
        assert(orch_scheduler_enqueue(&scheduler, &notes[4], 1u));
        assert(orch_scheduler_dispatch_performance(&scheduler, &engine,
                                                    &performance, 10u, 8u) == 1u);
        /* A full requested pool diverts the fifth divisi voice to part 1. */
        assert(performance.rejected_player_events == 0u);
        assert(orch_engine_active_voices(&engine) == 5u);
        assert(performance.player_active[4u]);
        assert(performance.player_part[4u] == 1u);
        {
            orch_event_t release = notes[0];
            orch_event_t next = notes[4];
            release.type = ORCH_EVENT_NOTE_OFF;
            release.target_frame = 20u;
            next.note_id = 300u;
            next.pitch = 72u;
            next.target_frame = 21u;
            assert(orch_scheduler_enqueue(&scheduler, &release, 1u));
            assert(orch_scheduler_enqueue(&scheduler, &next, 1u));
            assert(orch_scheduler_dispatch_performance(&scheduler, &engine,
                                                        &performance, 21u, 8u) == 2u);
            {
                uint8_t voice, found = 0u;
                for (voice = 0u; voice < ORCH_MAX_VOICES; ++voice) {
                    if (engine.voices[voice].active &&
                        engine.voices[voice].note_id == 300u) {
                        assert(engine.voices[voice].player == 0u);
                        found = 1u;
                    }
                }
                assert(found);
            }
        }
    }

    /* Out-of-range notes fall back to another compatible part. The NOTE_OFF
       carries the source part but is resolved to the actual NOTE_ON owner. */
    {
        orch_scheduler_t scheduler;
        orch_event_t note = {0}, release;
        orch_engine_init(&engine);
        orch_performance_init(&performance);
        performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */
        orch_scheduler_init(&scheduler);
        assert(orch_performance_set_part_register(&performance, 0u, 40u, 60u,
                                                   54u, ORCH_ROLE_LOW_FOUNDATION));
        assert(orch_performance_set_part_register(&performance, 1u, 61u, 84u,
                                                   72u, ORCH_ROLE_UPPER_MELODY));
        assert(!orch_performance_set_part_register(&performance, 0u, 70u, 60u,
                                                    65u, ORCH_ROLE_LOW_FOUNDATION));
        note.type = ORCH_EVENT_NOTE_ON;
        note.part = 0u; /* requested bass part cannot play MIDI 72 */
        note.pitch = 72u;
        note.velocity = 100u;
        note.note_id = 500u;
        note.target_frame = 10u;
        assert(orch_scheduler_enqueue(&scheduler, &note, 1u));
        assert(orch_scheduler_dispatch_performance(&scheduler, &engine,
                                                    &performance, 10u, 4u) == 1u);
        assert(engine.voices[0].part == 1u);
        assert(engine.voices[0].player == 4u);
        assert(performance.player_active[4u]);
        release = note;
        release.type = ORCH_EVENT_NOTE_OFF;
        release.target_frame = 20u;
        assert(orch_scheduler_enqueue(&scheduler, &release, 1u));
        assert(orch_scheduler_dispatch_performance(&scheduler, &engine,
                                                    &performance, 20u, 4u) == 1u);
        assert(!performance.player_active[4u]);
        assert(performance.player_note_id[4u] == 0u);
        assert(engine.voices[0].stage == ORCH_ENV_RELEASE);
    }

    /* At the phrase centre the conductor can route a compatible note to
       an upper-melody seat; at the downbeat it favours the low foundation.
       Both choices retain immutable note ownership for the matching release. */
    {
        orch_event_t note = {0}, release;
        orch_engine_init(&engine);
        orch_performance_init(&performance);
        performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */
        assert(orch_performance_set_part_register(&performance, 0u, 48u, 84u,
                                                   64u, ORCH_ROLE_INNER_HARMONY));
        assert(orch_performance_set_part_register(&performance, 1u, 48u, 84u,
                                                   64u, ORCH_ROLE_UPPER_MELODY));
        assert(orch_performance_set_part_register(&performance, 2u, 48u, 84u,
                                                   64u, ORCH_ROLE_LOW_FOUNDATION));
        orch_performance_update(&performance, &engine, 864u, &cue);
        assert(cue.phrase_phase > 50u && cue.phrase_phase < 80u);
        note.type = ORCH_EVENT_NOTE_ON; note.part = 0u; note.pitch = 64u;
        note.velocity = 90u; note.note_id = 700u;
        assert(orch_performance_assign_player_event(&performance, &note));
        assert(note.part == 1u);
        release = note; release.type = ORCH_EVENT_NOTE_OFF; release.part = 0u;
        assert(orch_performance_assign_player_event(&performance, &release));
        assert(release.part == 1u && !performance.player_active[release.player]);

        orch_performance_init(&performance);
        performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */
        assert(orch_performance_set_part_register(&performance, 0u, 48u, 84u,
                                                   64u, ORCH_ROLE_INNER_HARMONY));
        assert(orch_performance_set_part_register(&performance, 2u, 48u, 84u,
                                                   64u, ORCH_ROLE_LOW_FOUNDATION));
        orch_performance_update(&performance, &engine, 0u, &cue);
        assert(cue.downbeat);
        memset(&note, 0, sizeof(note));
        note.type = ORCH_EVENT_NOTE_ON; note.part = 0u; note.pitch = 64u;
        note.velocity = 90u; note.note_id = 701u;
        assert(orch_performance_assign_player_event(&performance, &note));
        assert(note.part == 2u);
    }

    /* Divisi keeps its destination through a phrase, then reevaluates at
       the next phrase. A cue change cannot steal a held note's NOTE_OFF. */
    {
        orch_event_t first = {0}, second = {0}, next_phrase = {0}, release;
        orch_engine_init(&engine);
        orch_performance_init(&performance);
        performance.conductor_divisi = 1u; /* (these cases test conductor divisi) */
        assert(orch_performance_set_part_register(&performance, 0u, 48u, 84u,
                                                   64u, ORCH_ROLE_INNER_HARMONY));
        assert(orch_performance_set_part_register(&performance, 1u, 48u, 84u,
                                                   64u, ORCH_ROLE_UPPER_MELODY));
        assert(orch_performance_set_part_register(&performance, 2u, 48u, 84u,
                                                   64u, ORCH_ROLE_LOW_FOUNDATION));
        orch_performance_update(&performance, &engine, 864u, &cue);
        first.type = ORCH_EVENT_NOTE_ON; first.part = 0u; first.pitch = 64u;
        first.velocity = 90u; first.note_id = 810u;
        assert(orch_performance_assign_player_event(&performance, &first));
        assert(first.part == 1u);

        orch_performance_update(&performance, &engine, 1400u, &cue);
        second = first; second.part = 0u; second.note_id = 811u;
        second.pitch = 65u; second.player = 0u;
        assert(orch_performance_assign_player_event(&performance, &second));
        assert(second.part == 1u);

        release = first; release.type = ORCH_EVENT_NOTE_OFF; release.part = 0u;
        assert(orch_performance_assign_player_event(&performance, &release));
        assert(release.part == 1u);

        orch_performance_update(&performance, &engine, 1536u, &cue);
        next_phrase.type = ORCH_EVENT_NOTE_ON; next_phrase.part = 0u;
        next_phrase.pitch = 64u; next_phrase.velocity = 90u;
        next_phrase.note_id = 812u;
        assert(orch_performance_assign_player_event(&performance, &next_phrase));
        assert(next_phrase.part == 2u);

        /* Percussion is always pinned to its requested part, even when the
           melodic route cache would otherwise prefer another destination. */
        {
            orch_event_t drum = {0};
            drum.type = ORCH_EVENT_NOTE_ON;
            drum.source = ORCH_EVENT_SOURCE_PERCUSSION;
            drum.part = 0u; drum.pitch = 64u; drum.velocity = 100u;
            drum.note_id = 813u;
            assert(orch_performance_assign_player_event(&performance, &drum));
            assert(drum.part == 0u);
        }
    }

    puts("ORCH performance adapter: conductor, section routing and four-player divisi allocation: ok");
    /* Default: the musician's orchestration. A note stays on its own part while
     * that part has a free player in range, whatever the conductor's phrase role;
     * other parts take only the overflow. */
    {
        orch_event_t ev;
        uint8_t k, moved = 0u;
        orch_performance_init(&performance);
        assert(performance.conductor_divisi == 0u);
        for (k = 0u; k < 4u; ++k) {
            memset(&ev, 0, sizeof(ev));
            ev.type = ORCH_EVENT_NOTE_ON; ev.part = 0u; ev.pitch = 62u; ev.velocity = 90u;
            ev.note_id = 900u + k;
            assert(orch_performance_assign_player_event(&performance, &ev));
            if (ev.part != 0u) moved++;
        }
        assert(moved < 4u);
        memset(&ev, 0, sizeof(ev));
        ev.type = ORCH_EVENT_NOTE_ON; ev.part = 0u; ev.pitch = 62u; ev.velocity = 90u; ev.note_id = 990u;
        orch_performance_init(&performance);
        assert(orch_performance_assign_player_event(&performance, &ev) && ev.part == 0u);
    }
    return 0;
}
