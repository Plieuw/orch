/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "orch_engine.h"

static int32_t energy(const int16_t *p, uint32_t samples)
{
    uint32_t i;
    int32_t total = 0;
    for (i = 0u; i < samples; ++i) {
        int32_t x = p[i];
        total += x < 0 ? -x : x;
    }
    return total;
}

static int32_t channel_energy(const int16_t *p, uint32_t frames, uint8_t channel)
{
    uint32_t i;
    int32_t total = 0;
    for (i = 0u; i < frames; ++i) {
        int32_t x = p[i * 2u + channel];
        total += x < 0 ? -x : x;
    }
    return total;
}

int main(void)
{
    static int16_t audio[12000u * 2u];
    orch_engine_t e;
    uint8_t i;
    orch_engine_init(&e);

    /* Four genuinely separate instrument families can sound at once. */
    assert(orch_engine_note_on(&e, 1u, 48u, 110u, 0u, ORCH_FAMILY_STRINGS));
    assert(orch_engine_note_on(&e, 2u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    assert(orch_engine_note_on(&e, 3u, 67u, 105u, 4u, ORCH_FAMILY_BRASS));
    assert(orch_engine_note_on(&e, 4u, 36u, 120u, 7u, ORCH_FAMILY_PERCUSSION));
    assert(orch_engine_active_voices(&e) == 4u);
    memset(audio, 0, sizeof(audio));
    orch_engine_render(&e, audio, 256u);
    assert(energy(audio, 512u) > 0);
    assert(channel_energy(audio, 256u, 0u) > 0);
    assert(channel_energy(audio, 256u, 1u) > 0);

    /* Isolate one part: CC11 zero must silence that part, not the ensemble. */
    orch_engine_init(&e);
    assert(orch_engine_note_on(&e, 10u, 60u, 100u, 0u, ORCH_FAMILY_STRINGS));
    memset(audio, 0, sizeof(audio));
    orch_engine_render(&e, audio, 128u);
    assert(channel_energy(audio, 128u, 0u) > 0);
    orch_engine_control_change(&e, 0u, 11u, 0u);
    memset(audio, 0, sizeof(audio));
    orch_engine_render(&e, audio, 128u);
    assert(channel_energy(audio, 128u, 0u) == 0);

    /* CC2 updates the active wind/brass voice on its own part. */
    orch_engine_init(&e);
    assert(orch_engine_note_on(&e, 11u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    orch_engine_control_change(&e, 2u, 2u, 24u);
    assert(e.voices[0].breath == 24u);

    /* Note IDs keep note-off ownership independent, even for equal pitches. */
    assert(orch_engine_note_on(&e, 5u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    assert(orch_engine_note_on(&e, 6u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    orch_engine_note_off(&e, 5u);
    assert(e.voices[1].stage == ORCH_ENV_RELEASE);
    assert(e.voices[2].stage != ORCH_ENV_RELEASE);

    /* Fill all slots, then verify deterministic bounded voice stealing. */
    orch_engine_init(&e);
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        assert(orch_engine_note_on(&e, (uint32_t)(100u + i),
                                   (uint8_t)(48u + i), 96u,
                                   (uint8_t)(i % ORCH_MAX_PARTS),
                                   ORCH_FAMILY_STRINGS));
    assert(orch_engine_active_voices(&e) == ORCH_MAX_VOICES);
    assert(orch_engine_note_on(&e, 999u, 72u, 100u, 0u, ORCH_FAMILY_BRASS));
    assert(e.voice_steals == 1u);
    assert(orch_engine_active_voices(&e) == ORCH_MAX_VOICES);

    orch_engine_all_notes_off(&e, ORCH_MAX_PARTS);
    orch_engine_render(&e, audio, 12000u);
    assert(orch_engine_active_voices(&e) == 0u);

    /* Scheduled Tonnetz/ARP events enter the same engine path. Event
       velocity changes the precomputed second-table scan rate; articulation
       is translated once at event time, never in the sample loop. */
    {
        orch_event_t event;
        orch_engine_t soft, strong, overlap;
        memset(&event, 0, sizeof(event));
        orch_engine_init(&soft);
        orch_engine_init(&strong);
        event.type = ORCH_EVENT_NOTE_ON;
        event.source = ORCH_EVENT_SOURCE_ARP;
        event.pitch = 60u;
        event.velocity = 32u;
        event.part = 0u;
        event.articulation = ORCH_EVENT_ARTIC_MARCATO;
        event.ornament = ORCH_EVENT_ORNAMENT_TRILL;
        event.note_id = 700u;
        assert(orch_engine_apply_event(&soft, &event));
        event.velocity = 120u;
        event.note_id = 701u;
        assert(orch_engine_apply_event(&strong, &event));
        assert(soft.voices[0].articulation == ORCH_ARTICULATION_MARCATO);
        assert(soft.voices[0].ornament == ORCH_EVENT_ORNAMENT_TRILL);
        assert(strong.voices[0].articulation == ORCH_ARTICULATION_MARCATO);
        assert(soft.voices[0].scan_phase_inc != strong.voices[0].scan_phase_inc);
        event.type = ORCH_EVENT_NOTE_OFF;
        event.note_id = 700u;
        assert(orch_engine_apply_event(&soft, &event));
        assert(soft.voices[0].stage == ORCH_ENV_RELEASE);
        orch_engine_init(&overlap);
        event.type = ORCH_EVENT_NOTE_ON;
        event.articulation = ORCH_EVENT_ARTIC_NONE;
        event.note_id = 702u;
        assert(orch_engine_apply_event(&overlap, &event));
        event.articulation = ORCH_EVENT_ARTIC_MARCATO;
        event.note_id = 703u;
        assert(orch_engine_apply_event(&overlap, &event));
        assert(overlap.voices[0].articulation == ORCH_ARTICULATION_NORMAL);
        assert(overlap.voices[1].articulation == ORCH_ARTICULATION_MARCATO);
    }
    puts("ORCH engine: scheduled events, phrase dynamics, ADSR, CC11/CC2, ownership, 16-voice allocation: ok");
    return 0;
}
