/* SPDX-License-Identifier: GPL-3.0-only */
/* Full instrument catalogue: every preset is valid, plays inside its register,
 * makes sound, and the channel-10 orchestral kit maps keys to kit pieces. */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "orch_instrument_preset.h"

static int32_t peak_after(orch_engine_t *e, uint32_t frames)
{
    static int16_t buf[2u * 256u];
    int32_t peak = 0;
    uint32_t done = 0u, i;
    while (done < frames) {
        uint16_t n = (uint16_t)((frames - done) > 256u ? 256u : (frames - done));
        orch_engine_render(e, buf, n);
        for (i = 0u; i < 2u * n; ++i) {
            int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
            if (a > peak) peak = a;
        }
        done += n;
    }
    return peak;
}

int main(void)
{
    orch_engine_t e;
    uint8_t id, n, family_count[ORCH_FAMILY_COUNT];
    memset(family_count, 0, sizeof(family_count));

    assert(ORCH_PRESET_COUNT == 34);
    for (id = 0u; id < (uint8_t)ORCH_PRESET_COUNT; ++id) {
        const orch_instrument_preset_t *p = orch_preset_get((orch_preset_id_t)id);
        const char *s = orch_preset_short_name((orch_preset_id_t)id);
        assert(p && p->name && p->name[0]);
        assert(s && strlen(s) >= 1u && strlen(s) <= 8u);
        assert(p->range_low < p->range_high);
        assert(p->range_center >= p->range_low && p->range_center <= p->range_high);
        assert(p->model_profile < ORCH_MODEL_PROFILE_COUNT);
        assert(p->family < ORCH_FAMILY_COUNT);
        assert(orch_preset_phrase_profile((orch_preset_id_t)id));
        family_count[p->family]++;

        /* Every instrument sounds at its preferred register on a fresh part. */
        orch_engine_init(&e);
        if (id == (uint8_t)ORCH_PRESET_ORCHESTRAL_KIT) continue; /* checked below */
        assert(orch_preset_note_on(&e, 1000u + id, p->range_center, 110u, 0u,
                                   (orch_preset_id_t)id));
        assert(e.part_model_profile[0] == p->model_profile);
        assert(peak_after(&e, 2048u) > 300);
    }
    assert(family_count[ORCH_FAMILY_STRINGS] == 5u);   /* incl. pizzicato */
    assert(family_count[ORCH_FAMILY_WOODWINDS] == 8u);
    assert(family_count[ORCH_FAMILY_BRASS] == 5u);
    assert(family_count[ORCH_FAMILY_PERCUSSION] == 16u); /* incl. harp/harpsichord, kit */

    /* Long-ringing mallets and harp: still audible after half a second,
     * gone after their ADSR decay (no stuck voice). */
    {
        static const orch_preset_id_t ringing[] = {
            ORCH_PRESET_VIBRAPHONE, ORCH_PRESET_TUBULAR_BELLS, ORCH_PRESET_HARP,
            ORCH_PRESET_GLOCKENSPIEL
        };
        for (n = 0u; n < sizeof(ringing) / sizeof(ringing[0]); ++n) {
            const orch_instrument_preset_t *p = orch_preset_get(ringing[n]);
            uint32_t t;
            orch_engine_init(&e);
            assert(orch_preset_note_on(&e, 77u, p->range_center, 120u, 0u, ringing[n]));
            orch_engine_note_off(&e, 77u);           /* one-shot: rings on */
            (void)peak_after(&e, 22050u);
            assert(e.voices[0].active);
            assert(peak_after(&e, 1024u) > 100);
            for (t = 0u; t < 300u && e.voices[0].active; ++t) (void)peak_after(&e, 2048u);
            assert(!e.voices[0].active);
        }
    }
    /* Woodblock and xylophone are short. */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 5u, 80u, 120u, 0u, ORCH_PRESET_WOODBLOCK));
    (void)peak_after(&e, 22050u);
    assert(!e.voices[0].active);

    /* Register: impossible notes are rejected, never shifted. */
    {
        orch_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.type = ORCH_EVENT_NOTE_ON; ev.part = 0u; ev.velocity = 100u;
        ev.pitch = 30u;
        assert(!orch_preset_prepare_event(&ev, ORCH_PRESET_GLOCKENSPIEL));
        ev.pitch = 90u;
        assert(orch_preset_prepare_event(&ev, ORCH_PRESET_GLOCKENSPIEL));
        ev.pitch = 20u;
        assert(orch_preset_prepare_event(&ev, ORCH_PRESET_CONTRABASSOON) == 0);
        ev.pitch = 24u;
        assert(orch_preset_prepare_event(&ev, ORCH_PRESET_CONTRABASSOON));
    }

    /* Channel-10 orchestral kit. */
    assert(orch_drum_map_find(36u) == ORCH_PRESET_BASS_DRUM);
    assert(orch_drum_map_find(38u) == ORCH_PRESET_CONCERT_SNARE);
    assert(orch_drum_map_find(47u) == ORCH_PRESET_TIMPANI);
    assert(orch_drum_map_find(49u) == ORCH_PRESET_SUSPENDED_CYMBAL);
    assert(orch_drum_map_find(54u) == ORCH_PRESET_TAMBOURINE);
    assert(orch_drum_map_find(81u) == ORCH_PRESET_ORCHESTRAL_TRIANGLE);
    assert(orch_drum_map_find(86u) == ORCH_PRESET_TUBULAR_BELLS);
    assert(orch_drum_map_find(60u) == ORCH_PRESET_COUNT);
    for (n = 35u; n <= 86u; ++n) {
        orch_preset_id_t k = orch_drum_map_find(n);
        if (k != ORCH_PRESET_COUNT)
            assert(orch_preset_get(k)->family == ORCH_FAMILY_PERCUSSION);
    }
    /* Engine kit and preset kit map agree; the kit part picks bodies by key. */
    for (n = 35u; n <= 86u; ++n) {
        orch_preset_id_t k = orch_drum_map_find(n);
        if (k != ORCH_PRESET_COUNT)
            assert(orch_engine_kit_profile(n) == orch_preset_get(k)->model_profile);
        else if (n != 39u && n != 42u && n != 44u && n != 46u)
            assert(orch_engine_kit_profile(n) == ORCH_MODEL_PROFILE_COUNT);
    }
    orch_engine_init(&e);
    assert(orch_preset_apply(&e, 7u, ORCH_PRESET_ORCHESTRAL_KIT));
    assert(e.part_kit[7]);
    assert(orch_engine_note_on(&e, 900u, 36u, 120u, 7u, ORCH_FAMILY_PERCUSSION));
    assert(orch_engine_note_on(&e, 901u, 38u, 120u, 7u, ORCH_FAMILY_PERCUSSION));
    assert(orch_engine_note_on(&e, 902u, 81u, 120u, 7u, ORCH_FAMILY_PERCUSSION));
    assert(e.voices[0].model_profile == ORCH_PERCUSSION_PROFILE_BASS_DRUM);
    assert(e.voices[1].model_profile == ORCH_PERCUSSION_PROFILE_SNARE);
    assert(e.voices[2].model_profile == ORCH_PERCUSSION_PROFILE_TRIANGLE);
    assert(!orch_engine_note_on(&e, 903u, 60u, 120u, 7u, ORCH_FAMILY_PERCUSSION));
    assert(peak_after(&e, 1024u) > 300);
    /* Switching away from the kit clears kit mode once the part is silent. */
    orch_engine_init(&e);
    assert(orch_preset_apply(&e, 7u, ORCH_PRESET_ORCHESTRAL_KIT));
    assert(orch_preset_apply(&e, 7u, ORCH_PRESET_TIMPANI));
    assert(!e.part_kit[7]);
    printf("catalogue: %d presets ok\n", (int)ORCH_PRESET_COUNT);
    return 0;
}
