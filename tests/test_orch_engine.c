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

    /* Marcato and staccato alter the instrument's onset at NOTE_ON.
     * Check every pitched family; percussion keeps its transient attack. */
    {
        const orch_family_t families[3] = {
            ORCH_FAMILY_STRINGS, ORCH_FAMILY_WOODWINDS, ORCH_FAMILY_BRASS
        };
        uint8_t f;
        for (f = 0u; f < 3u; ++f) {
            uint32_t legato_step, marcato_step, staccato_step;
            orch_engine_init(&e);
            assert(orch_engine_note_on_articulated(&e, 501u + f, 60u, 100u,
                0u, 0u, families[f], ORCH_ARTICULATION_LEGATO));
            legato_step = e.voices[0].env_step;
            orch_engine_init(&e);
            assert(orch_engine_note_on_articulated(&e, 511u + f, 60u, 100u,
                0u, 0u, families[f], ORCH_ARTICULATION_MARCATO));
            marcato_step = e.voices[0].env_step;
            orch_engine_init(&e);
            assert(orch_engine_note_on_articulated(&e, 521u + f, 60u, 100u,
                0u, 0u, families[f], ORCH_ARTICULATION_STACCATO));
            staccato_step = e.voices[0].env_step;
            assert(marcato_step > legato_step);
            assert(staccato_step > legato_step);
        }
        {
            uint32_t percussion_legato;
            orch_engine_init(&e);
            assert(orch_engine_note_on_articulated(&e, 530u, 60u, 100u, 0u,
                0u, ORCH_FAMILY_PERCUSSION, ORCH_ARTICULATION_LEGATO));
            percussion_legato = e.voices[0].env_step;
            orch_engine_init(&e);
            assert(orch_engine_note_on_articulated(&e, 531u, 60u, 100u, 0u,
                0u, ORCH_FAMILY_PERCUSSION, ORCH_ARTICULATION_MARCATO));
            assert(e.voices[0].env_step == percussion_legato);
        }
    }

    /* Every pitched instrument profile receives its own bounded
     * NOTE_ON articulation coefficients. This is event-side work only. */
    {
        static const uint8_t profiles[13] = {
            ORCH_STRING_PROFILE_VIOLIN, ORCH_STRING_PROFILE_VIOLA,
            ORCH_STRING_PROFILE_CELLO, ORCH_STRING_PROFILE_CONTRABASS,
            ORCH_WIND_PROFILE_FLUTE, ORCH_WIND_PROFILE_PICCOLO,
            ORCH_WIND_PROFILE_OBOE, ORCH_WIND_PROFILE_CLARINET,
            ORCH_WIND_PROFILE_BASSOON, ORCH_BRASS_PROFILE_HORN,
            ORCH_BRASS_PROFILE_TRUMPET, ORCH_BRASS_PROFILE_TROMBONE,
            ORCH_BRASS_PROFILE_TUBA
        };
        static const orch_family_t profile_families[13] = {
            ORCH_FAMILY_STRINGS, ORCH_FAMILY_STRINGS,
            ORCH_FAMILY_STRINGS, ORCH_FAMILY_STRINGS,
            ORCH_FAMILY_WOODWINDS, ORCH_FAMILY_WOODWINDS,
            ORCH_FAMILY_WOODWINDS, ORCH_FAMILY_WOODWINDS,
            ORCH_FAMILY_WOODWINDS, ORCH_FAMILY_BRASS,
            ORCH_FAMILY_BRASS, ORCH_FAMILY_BRASS, ORCH_FAMILY_BRASS
        };
        uint8_t p;
        for (p = 0u; p < 13u; ++p) {
            uint32_t legato_step, marcato_step, staccato_step;
            orch_engine_init(&e);
            e.part_model_profile[0] = profiles[p];
            assert(orch_engine_note_on_articulated(&e, 600u + p, 60u, 100u,
                0u, 0u, profile_families[p], ORCH_ARTICULATION_LEGATO));
            legato_step = e.voices[0].env_step;
            orch_engine_init(&e);
            e.part_model_profile[0] = profiles[p];
            assert(orch_engine_note_on_articulated(&e, 620u + p, 60u, 100u,
                0u, 0u, profile_families[p], ORCH_ARTICULATION_MARCATO));
            marcato_step = e.voices[0].env_step;
            orch_engine_init(&e);
            e.part_model_profile[0] = profiles[p];
            assert(orch_engine_note_on_articulated(&e, 640u + p, 60u, 100u,
                0u, 0u, profile_families[p], ORCH_ARTICULATION_STACCATO));
            staccato_step = e.voices[0].env_step;
            assert(marcato_step > legato_step);
            assert(staccato_step > legato_step);
        }
    }

    /* CC2 is bow energy for sustained strings: lower pressure must
     * produce a lower level, while the plucked articulation stays event-driven. */
    {
        static int16_t soft_bow[512], firm_bow[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on_articulated(&e, 111u, 60u, 110u, 0u, 0u,
                                               ORCH_FAMILY_STRINGS,
                                               ORCH_ARTICULATION_LEGATO));
        orch_engine_control_change(&e, 0u, 2u, 40u);
        orch_engine_render(&e, soft_bow, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on_articulated(&e, 112u, 60u, 110u, 0u, 0u,
                                               ORCH_FAMILY_STRINGS,
                                               ORCH_ARTICULATION_LEGATO));
        orch_engine_control_change(&e, 0u, 2u, 120u);
        orch_engine_render(&e, firm_bow, 256u);
        assert(energy(firm_bow, 512u) > energy(soft_bow, 512u));
    }

    /* Note IDs keep note-off ownership independent, even for equal pitches. */
    assert(orch_engine_note_on(&e, 5u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    assert(orch_engine_note_on(&e, 6u, 60u, 100u, 2u, ORCH_FAMILY_WOODWINDS));
    orch_engine_note_off(&e, 5u);
    assert(e.voices[1].stage == ORCH_ENV_RELEASE);
    assert(e.voices[2].stage != ORCH_ENV_RELEASE);

    /* Bow-pressure response is profile-specific but cached per voice. The
     * nonlinear response is bypassed by pizzicato, whose excitation is a pluck. */
    {
        static const uint8_t profiles[4] = {
            ORCH_STRING_PROFILE_VIOLIN, ORCH_STRING_PROFILE_VIOLA,
            ORCH_STRING_PROFILE_CELLO, ORCH_STRING_PROFILE_CONTRABASS
        };
        static const uint8_t curves[4] = { 6u, 4u, 3u, 2u };
        uint8_t p;
        for (p = 0u; p < 4u; ++p) {
            orch_engine_init(&e);
            e.part_model_profile[0] = profiles[p];
            assert(orch_engine_note_on_articulated(&e, 880u + p, 60u, 100u,
                0u, 0u, ORCH_FAMILY_STRINGS, ORCH_ARTICULATION_LEGATO));
            assert(e.voices[0].string_bow_curve == curves[p]);
        }
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on_articulated(&e, 889u, 60u, 100u, 0u, 0u,
            ORCH_FAMILY_STRINGS, ORCH_ARTICULATION_PIZZICATO));
        assert(e.voices[0].string_bow_curve == 6u);
        assert(e.voices[0].articulation == ORCH_ARTICULATION_PIZZICATO);
    }

    /* Articulation reaches the renderer; pizzicato uses a separate decaying excitation. */
    orch_engine_init(&e);
    assert(orch_engine_note_on_articulated(&e, 20u, 60u, 110u, 0u, 0u,
                                           ORCH_FAMILY_STRINGS,
                                           ORCH_ARTICULATION_PIZZICATO));
    assert(e.voices[0].articulation == ORCH_ARTICULATION_PIZZICATO);
    assert(e.voices[0].excitation == 32767u);
    memset(audio, 0, sizeof(audio));
    orch_engine_render(&e, audio, 256u);
    assert(e.voices[0].excitation < 32767u);

    /* Distinct string profiles are copied into each active voice. */
    orch_engine_init(&e);
    e.part_model_profile[0] = ORCH_STRING_PROFILE_CELLO;
    assert(orch_engine_note_on(&e, 23u, 48u, 110u, 0u, ORCH_FAMILY_STRINGS));
    assert(e.voices[0].model_profile == ORCH_STRING_PROFILE_CELLO);

    /* String register spectra are selected and cached at NOTE_ON. */
    {
        const int16_t *low_table, *high_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on(&e, 231u, 40u, 110u, 0u, ORCH_FAMILY_STRINGS));
        low_table = e.voices[0].wave_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on(&e, 232u, 84u, 110u, 0u, ORCH_FAMILY_STRINGS));
        high_table = e.voices[0].wave_table;
        assert(low_table != 0 && high_table != 0 && low_table != high_table);
    }

    /* String register seams use a second cached table only in narrow
     * overlap zones. The two scans share phase and morph the spectrum. */
    {
        const int16_t *primary, *secondary;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on(&e, 235u, 47u, 110u, 0u, ORCH_FAMILY_STRINGS));
        primary = e.voices[0].wave_table;
        secondary = e.voices[0].wave_table_secondary;
        assert(primary != 0 && secondary != 0 && primary != secondary);
        assert(e.voices[0].wave_table_mix > 0u);
        assert(e.voices[0].wave_table_mix < 255u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on(&e, 236u, 52u, 110u, 0u, ORCH_FAMILY_STRINGS));
        assert(e.voices[0].wave_table_secondary == 0);
        assert(e.voices[0].wave_table_mix == 0u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_CELLO;
        assert(orch_engine_note_on(&e, 237u, 76u, 110u, 0u, ORCH_FAMILY_STRINGS));
        assert(e.voices[0].wave_table_secondary != 0);
        assert(e.voices[0].wave_table_mix > 0u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on_articulated(&e, 238u, 47u, 110u, 0u, 0u,
            ORCH_FAMILY_STRINGS, ORCH_ARTICULATION_PIZZICATO));
        assert(e.voices[0].wave_table_secondary == 0);
    }

    /* Woodwind extreme-register spectra are also cached outside the sample loop. */
    {
        const int16_t *low_table, *high_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_FLUTE;
        assert(orch_engine_note_on(&e, 233u, 40u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        low_table = e.voices[0].wave_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_FLUTE;
        assert(orch_engine_note_on(&e, 234u, 96u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        high_table = e.voices[0].wave_table;
        assert(low_table != 0 && high_table != 0 && low_table != high_table);
    }

    /* Every string and wind profile keeps its own low/mid/high spectra.
     * The selected pointers are cached at NOTE_ON; sample rendering only
     * performs the existing table interpolation. */
    {
        static const uint8_t string_profiles[4] = {
            ORCH_STRING_PROFILE_VIOLIN, ORCH_STRING_PROFILE_VIOLA,
            ORCH_STRING_PROFILE_CELLO, ORCH_STRING_PROFILE_CONTRABASS
        };
        static const uint8_t wind_profiles[5] = {
            ORCH_WIND_PROFILE_FLUTE, ORCH_WIND_PROFILE_PICCOLO,
            ORCH_WIND_PROFILE_OBOE, ORCH_WIND_PROFILE_CLARINET,
            ORCH_WIND_PROFILE_BASSOON
        };
        const int16_t *seen[5][3];
        uint8_t p, r;
        for (p = 0u; p < 4u; ++p) {
            for (r = 0u; r < 3u; ++r) {
                const uint8_t pitch[3] = { 40u, 66u, 90u };
                orch_engine_init(&e);
                e.part_model_profile[0] = string_profiles[p];
                assert(orch_engine_note_on(&e, 700u + p * 3u + r,
                    pitch[r], 100u, 0u, ORCH_FAMILY_STRINGS));
                seen[p][r] = e.voices[0].wave_table;
                assert(seen[p][r] != 0);
            }
            assert(seen[p][0] != seen[p][1]);
            assert(seen[p][1] != seen[p][2]);
            assert(seen[p][0] != seen[p][2]);
            if (p) {
                assert(seen[p][0] != seen[0][0]);
                assert(seen[p][1] != seen[0][1]);
                assert(seen[p][2] != seen[0][2]);
            }
        }
        for (p = 0u; p < 5u; ++p) {
            const uint8_t pitch[3] = { 40u, 60u, 90u };
            for (r = 0u; r < 3u; ++r) {
                orch_engine_init(&e);
                e.part_model_profile[0] = wind_profiles[p];
                assert(orch_engine_note_on(&e, 730u + p * 3u + r,
                    pitch[r], 100u, 0u, ORCH_FAMILY_WOODWINDS));
                seen[p][r] = e.voices[0].wave_table;
                assert(seen[p][r] != 0);
            }
            assert(seen[p][0] != seen[p][1]);
            assert(seen[p][1] != seen[p][2]);
            assert(seen[p][0] != seen[p][2]);
            if (p) {
                assert(seen[p][0] != seen[0][0]);
                assert(seen[p][1] != seen[0][1]);
                assert(seen[p][2] != seen[0][2]);
            }
        }
    }

    /* Brass profiles also retain their own register spectra. */
    {
        static const uint8_t brass_profiles[4] = {
            ORCH_BRASS_PROFILE_HORN, ORCH_BRASS_PROFILE_TRUMPET,
            ORCH_BRASS_PROFILE_TROMBONE, ORCH_BRASS_PROFILE_TUBA
        };
        const uint8_t pitch[3] = { 40u, 66u, 90u };
        const int16_t *tables[4][3];
        uint8_t p, r;
        for (p = 0u; p < 4u; ++p) {
            for (r = 0u; r < 3u; ++r) {
                orch_engine_init(&e);
                e.part_model_profile[0] = brass_profiles[p];
                assert(orch_engine_note_on(&e, 760u + p * 3u + r,
                    pitch[r], 100u, 0u, ORCH_FAMILY_BRASS));
                tables[p][r] = e.voices[0].wave_table;
                assert(tables[p][r] != 0);
            }
            assert(tables[p][0] != tables[p][1]);
            assert(tables[p][1] != tables[p][2]);
            assert(tables[p][0] != tables[p][2]);
            if (p) {
                assert(tables[p][0] != tables[0][0]);
                assert(tables[p][1] != tables[0][1]);
                assert(tables[p][2] != tables[0][2]);
            }
        }
    }

    /* Bowed and plucked excitation paths must not produce identical buffers. */
    {
        static int16_t bowed[512], plucked[512];
        orch_engine_init(&e);
        assert(orch_engine_note_on_articulated(&e, 21u, 60u, 110u, 0u, 0u,
                                               ORCH_FAMILY_STRINGS,
                                               ORCH_ARTICULATION_LEGATO));
        orch_engine_render(&e, bowed, 256u);
        orch_engine_init(&e);
        assert(orch_engine_note_on_articulated(&e, 22u, 60u, 110u, 0u, 0u,
                                               ORCH_FAMILY_STRINGS,
                                               ORCH_ARTICULATION_PIZZICATO));
        orch_engine_render(&e, plucked, 256u);
        assert(memcmp(bowed, plucked, sizeof(bowed)) != 0);
    }

    /* Violin and cello profiles use distinct shared spectra. */
    {
        static int16_t violin[512], cello[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_VIOLIN;
        assert(orch_engine_note_on(&e, 24u, 48u, 110u, 0u, ORCH_FAMILY_STRINGS));
        orch_engine_render(&e, violin, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_STRING_PROFILE_CELLO;
        assert(orch_engine_note_on(&e, 25u, 48u, 110u, 0u, ORCH_FAMILY_STRINGS));
        orch_engine_render(&e, cello, 256u);
        assert(memcmp(violin, cello, sizeof(violin)) != 0);
    }

    /* Flute and reed profiles select distinct shared wind tables. */
    {
        static int16_t flute[512], oboe[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_FLUTE;
        assert(orch_engine_note_on(&e, 26u, 72u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, flute, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_OBOE;
        assert(orch_engine_note_on(&e, 27u, 72u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        orch_engine_render(&e, oboe, 256u);
        assert(memcmp(flute, oboe, sizeof(flute)) != 0);
    }

    /* Horn and trumpet profiles use different shared brass spectra. */
    {
        static int16_t horn[512], trumpet[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_BRASS_PROFILE_HORN;
        assert(orch_engine_note_on(&e, 28u, 60u, 110u, 0u, ORCH_FAMILY_BRASS));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, horn, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_BRASS_PROFILE_TRUMPET;
        assert(orch_engine_note_on(&e, 29u, 60u, 110u, 0u, ORCH_FAMILY_BRASS));
        orch_engine_render(&e, trumpet, 256u);
        assert(memcmp(horn, trumpet, sizeof(horn)) != 0);
    }

    /* Trumpet register colour is selected once at NOTE_ON, not in the sample loop. */
    {
        static int16_t low[512], middle[512], high[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_BRASS_PROFILE_TRUMPET;
        assert(orch_engine_note_on(&e, 291u, 48u, 110u, 0u, ORCH_FAMILY_BRASS));
        orch_engine_render(&e, low, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_BRASS_PROFILE_TRUMPET;
        assert(orch_engine_note_on(&e, 292u, 66u, 110u, 0u, ORCH_FAMILY_BRASS));
        orch_engine_render(&e, middle, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_BRASS_PROFILE_TRUMPET;
        assert(orch_engine_note_on(&e, 293u, 84u, 110u, 0u, ORCH_FAMILY_BRASS));
        orch_engine_render(&e, high, 256u);
        assert(e.voices[0].wave_table != 0);
        assert(memcmp(low, middle, sizeof(low)) != 0);
        assert(memcmp(middle, high, sizeof(middle)) != 0);
    }

    /* Timpani uses a pitched modal-like table; snare uses a short noise/body transient. */
    {
        static int16_t timpani[512], snare[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
        assert(orch_engine_note_on(&e, 30u, 48u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, timpani, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_SNARE;
        assert(orch_engine_note_on(&e, 31u, 48u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        assert(e.voices[0].wave_table == 0);
        orch_engine_render(&e, snare, 256u);
        assert(memcmp(timpani, snare, sizeof(timpani)) != 0);
    }

    /* Timpani is pitched: low, middle and high drum registers select
     * different pre-shaped spectra once at NOTE_ON, not in the sample loop. */
    {
        const int16_t *low_table, *middle_table, *high_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
        assert(orch_engine_note_on(&e, 910u, 40u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        low_table = e.voices[0].wave_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
        assert(orch_engine_note_on(&e, 911u, 50u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        middle_table = e.voices[0].wave_table;
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
        assert(orch_engine_note_on(&e, 912u, 58u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        high_table = e.voices[0].wave_table;
        assert(low_table != 0 && middle_table != 0 && high_table != 0);
        assert(low_table != middle_table && middle_table != high_table);
        assert(low_table != high_table);
    }

    /* Percussion is a one-shot: NOTE_OFF cannot truncate its natural decay. */
    orch_engine_init(&e);
    e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
    assert(orch_engine_note_on(&e, 390u, 48u, 110u, 0u,
                               ORCH_FAMILY_PERCUSSION));
    orch_engine_render(&e, audio, 128u);
    assert(e.voices[0].active);
    assert(e.voices[0].stage == ORCH_ENV_DECAY);
    orch_engine_note_off(&e, 390u);
    assert(e.voices[0].stage == ORCH_ENV_DECAY);
    orch_engine_render(&e, audio, 64u);
    assert(e.voices[0].active);

    /* ALL_NOTES_OFF releases sustained notes but leaves percussion tails intact. */
    orch_engine_init(&e);
    e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TIMPANI;
    assert(orch_engine_note_on(&e, 391u, 48u, 110u, 0u,
                               ORCH_FAMILY_PERCUSSION));
    e.part_model_profile[1] = ORCH_STRING_PROFILE_VIOLIN;
    assert(orch_engine_note_on(&e, 392u, 60u, 100u, 1u,
                               ORCH_FAMILY_STRINGS));
    orch_engine_render(&e, audio, 128u);
    assert(e.voices[0].stage == ORCH_ENV_DECAY);
    orch_engine_all_notes_off(&e, ORCH_MAX_PARTS);
    assert(e.voices[0].stage == ORCH_ENV_DECAY);
    assert(e.voices[1].stage == ORCH_ENV_RELEASE);
    orch_engine_render(&e, audio, 64u);
    assert(e.voices[0].active);

    /* Added event-driven orchestral percussion profiles stay in the shared path. */
    {
        static int16_t bass_drum[512], cymbal[512], triangle_hit[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_BASS_DRUM;
        assert(orch_engine_note_on(&e, 32u, 36u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, bass_drum, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_CYMBAL;
        assert(orch_engine_note_on(&e, 33u, 72u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, cymbal, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_TRIANGLE;
        assert(orch_engine_note_on(&e, 34u, 84u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        assert(e.voices[0].wave_table != 0);
        orch_engine_render(&e, triangle_hit, 256u);
        assert(memcmp(bass_drum, cymbal, sizeof(bass_drum)) != 0);
        assert(memcmp(cymbal, triangle_hit, sizeof(cymbal)) != 0);
    }

    /* Bassoon and bass drum must not alias their neighboring family profiles. */
    {
        static int16_t bassoon[512], reed[512], bass_drum[512], flute[512];
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_BASSOON;
        assert(orch_engine_note_on(&e, 35u, 48u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        orch_engine_render(&e, bassoon, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_OBOE;
        assert(orch_engine_note_on(&e, 36u, 48u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        orch_engine_render(&e, reed, 256u);
        assert(memcmp(bassoon, reed, sizeof(bassoon)) != 0);

        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_PERCUSSION_PROFILE_BASS_DRUM;
        assert(orch_engine_note_on(&e, 37u, 36u, 110u, 0u, ORCH_FAMILY_PERCUSSION));
        orch_engine_render(&e, bass_drum, 256u);
        orch_engine_init(&e);
        e.part_model_profile[0] = ORCH_WIND_PROFILE_FLUTE;
        assert(orch_engine_note_on(&e, 38u, 60u, 110u, 0u, ORCH_FAMILY_WOODWINDS));
        orch_engine_render(&e, flute, 256u);
        assert(memcmp(bass_drum, flute, sizeof(bass_drum)) != 0);
    }

    /* Percussion profiles cache distinct noise colour and transient decay.
     * Only the snare/cymbal families use substantial noise; all hits have
     * their own bounded excitation tail. */
    {
        static const uint8_t profiles[5] = {
            ORCH_PERCUSSION_PROFILE_TIMPANI, ORCH_PERCUSSION_PROFILE_SNARE,
            ORCH_PERCUSSION_PROFILE_BASS_DRUM, ORCH_PERCUSSION_PROFILE_CYMBAL,
            ORCH_PERCUSSION_PROFILE_TRIANGLE
        };
        static const uint8_t noise_mix[5] = { 5u, 112u, 12u, 82u, 2u };
        /* measured T60s; cymbal and triangle ring on (their ADSR decay shapes them) */
        static const uint16_t decay[5] = {
            32720u, 32750u, 32763u, ORCH_EXCITATION_SUSTAIN, ORCH_EXCITATION_SUSTAIN
        };
        uint8_t p;
        for (p = 0u; p < 5u; ++p) {
            orch_engine_init(&e);
            e.part_model_profile[0] = profiles[p];
            assert(orch_engine_note_on(&e, 900u + p, 60u, 110u, 0u,
                                       ORCH_FAMILY_PERCUSSION));
            assert(e.voices[0].percussion_noise_mix == noise_mix[p]);
            assert(e.voices[0].excitation_decay == decay[p]);
            assert(e.voices[0].excitation == 32767u);
            {
                uint16_t before = e.voices[0].excitation;
                orch_engine_render(&e, audio, 64u);
                if (decay[p] != ORCH_EXCITATION_SUSTAIN) assert(e.voices[0].excitation < before);
                else assert(e.voices[0].excitation == before && e.voices[0].active);
            }
            assert(e.voices[0].wind_noise_mix == 0u);
            assert(e.voices[0].brass_pressure_curve == 0u);
        }
    }

    /* Wind excitation colour and brass pressure response are profile data
     * cached at NOTE_ON. Closed wind breath must not advance its noise source. */
    {
        static const uint8_t wind_profiles[5] = {
            ORCH_WIND_PROFILE_FLUTE, ORCH_WIND_PROFILE_PICCOLO,
            ORCH_WIND_PROFILE_OBOE, ORCH_WIND_PROFILE_CLARINET,
            ORCH_WIND_PROFILE_BASSOON
        };
        static const uint8_t wind_mix[5] = { 4u, 5u, 2u, 1u, 2u };   /* measured breath noise */
        static const uint8_t wind_curve[5] = { 1u, 2u, 5u, 4u, 3u };
        static const uint8_t brass_profiles[4] = {
            ORCH_BRASS_PROFILE_HORN, ORCH_BRASS_PROFILE_TRUMPET,
            ORCH_BRASS_PROFILE_TROMBONE, ORCH_BRASS_PROFILE_TUBA
        };
        static const uint8_t brass_curve[4] = { 2u, 4u, 3u, 1u };
        uint8_t p;
        for (p = 0u; p < 5u; ++p) {
            orch_engine_init(&e);
            e.part_model_profile[0] = wind_profiles[p];
            assert(orch_engine_note_on(&e, 800u + p, 60u, 100u, 0u,
                                       ORCH_FAMILY_WOODWINDS));
            assert(e.voices[0].wind_noise_mix == wind_mix[p]);
            assert(e.voices[0].wind_breath_curve == wind_curve[p]);
            assert(e.voices[0].brass_pressure_curve == 0u);
            orch_engine_control_change(&e, 0u, 2u, 0u);
            {
                uint32_t noise_before = e.voices[0].noise;
                orch_engine_render(&e, audio, 32u);
                assert(e.voices[0].noise == noise_before);
            }
        }
        for (p = 0u; p < 4u; ++p) {
            orch_engine_init(&e);
            e.part_model_profile[0] = brass_profiles[p];
            assert(orch_engine_note_on(&e, 820u + p, 60u, 100u, 0u,
                                       ORCH_FAMILY_BRASS));
            assert(e.voices[0].brass_pressure_curve == brass_curve[p]);
            assert(e.voices[0].wind_noise_mix == 0u);
            assert(e.voices[0].wind_breath_curve == 0u);
        }
    }

    /* A full ensemble must not cut a held note in another part. */
    orch_engine_init(&e);
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        assert(orch_engine_note_on(&e, (uint32_t)(100u + i),
                                   (uint8_t)(48u + i), 96u,
                                   (uint8_t)(i % ORCH_MAX_PARTS),
                                   ORCH_FAMILY_STRINGS));
    assert(orch_engine_active_voices(&e) == ORCH_MAX_VOICES);
    assert(!orch_engine_note_on(&e, 999u, 72u, 100u, 0u, ORCH_FAMILY_BRASS));
    assert(e.voice_steals == 0u);
    assert(e.rejected_notes == 1u);
    assert(orch_engine_active_voices(&e) == ORCH_MAX_VOICES);
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        assert(e.voices[i].note_id == (uint32_t)(100u + i));

    orch_engine_all_notes_off(&e, ORCH_MAX_PARTS);
    orch_engine_render(&e, audio, 12000u);
    assert(orch_engine_active_voices(&e) == 0u);

    /* CC74 timbre morph is profile-specific at control rate. Strings are
     * restrained, winds more responsive, brass opens most strongly, and
     * percussion is unaffected because it has no secondary wavetable. */
    {
        static const uint8_t profiles[4] = {
            ORCH_STRING_PROFILE_VIOLIN, ORCH_WIND_PROFILE_FLUTE,
            ORCH_BRASS_PROFILE_TRUMPET, ORCH_PERCUSSION_PROFILE_TIMPANI
        };
        static const uint8_t sensitivities[4] = { 58u, 82u, 96u, 0u };
        static const uint8_t pitches[4] = { 47u, 48u, 60u, 48u };
        static const orch_family_t families[4] = {
            ORCH_FAMILY_STRINGS, ORCH_FAMILY_WOODWINDS,
            ORCH_FAMILY_BRASS, ORCH_FAMILY_PERCUSSION
        };
        uint8_t base[4], p;
        orch_engine_init(&e);
        for (p = 0u; p < 4u; ++p) {
            e.part_model_profile[p] = profiles[p];
            assert(orch_engine_note_on(&e, 900u + p, pitches[p], 100u,
                                       p, families[p]));
            base[p] = e.voices[p].wave_table_base_mix;
            if (p < 3u) assert(e.voices[p].wave_table_secondary != 0);
            else assert(e.voices[p].wave_table_secondary == 0);
        }
        for (p = 0u; p < 4u; ++p) {
            uint16_t expected;
            orch_engine_control_change(&e, p, 74u, 127u);
            expected = (uint16_t)base[p] +
                ((uint16_t)63u * sensitivities[p]) / 127u;
            assert(e.voices[p].wave_table_mix ==
                   (uint8_t)(expected > 255u ? 255u : expected));
        }
        assert(((int16_t)e.voices[2].wave_table_mix - (int16_t)base[2]) >
               ((int16_t)e.voices[1].wave_table_mix - (int16_t)base[1]));
        assert(((int16_t)e.voices[1].wave_table_mix - (int16_t)base[1]) >
               ((int16_t)e.voices[0].wave_table_mix - (int16_t)base[0]));
        assert(e.voices[3].wave_table_mix == 0u);
        for (p = 0u; p < 4u; ++p) {
            orch_engine_control_change(&e, p, 74u, 64u);
            assert(e.voices[p].wave_table_mix == base[p]);
        }
    }

    /* A part cannot change instrument family while it owns a live
     * voice, even when other voice slots are free. After its release tail
     * ends, a legacy caller may select another family and gets that
     * family's safe default model profile. */
    {
        orch_engine_init(&e);
        assert(orch_engine_note_on(&e, 990u, 60u, 100u, 0u,
                                   ORCH_FAMILY_STRINGS));
        assert(!orch_engine_note_on(&e, 991u, 48u, 100u, 0u,
                                    ORCH_FAMILY_BRASS));
        assert(e.part_family[0] == ORCH_FAMILY_STRINGS);
        assert(e.part_model_profile[0] == ORCH_STRING_PROFILE_VIOLIN);
        assert(e.voices[0].note_id == 990u);
        orch_engine_note_off(&e, 990u);
        orch_engine_render(&e, audio, 6000u);
        assert(orch_engine_active_voices(&e) == 0u);
        assert(orch_engine_note_on(&e, 992u, 48u, 100u, 0u,
                                   ORCH_FAMILY_BRASS));
        assert(e.part_family[0] == ORCH_FAMILY_BRASS);
        assert(e.part_model_profile[0] == ORCH_BRASS_PROFILE_HORN);
        assert(e.voices[0].model_profile == ORCH_BRASS_PROFILE_HORN);
    }

    /* The integrated room path still renders the dry orchestra while
     * feeding the four section buses into one shared reverb instance. */
    {
        static orch_reverb_t room;
        orch_reverb_config_t config;
        orch_reverb_config_init(&config);
        config.wet = 64u;
        for (i = 0u; i < ORCH_REVERB_SECTIONS; ++i)
            config.send[i] = 127u;
        orch_reverb_init(&room, &config);
        orch_engine_init(&e);
        assert(orch_engine_note_on(&e, 1001u, 60u, 110u, 0u,
                                   ORCH_FAMILY_STRINGS));
        memset(audio, 0, sizeof(audio));
        orch_engine_render_reverb(&e, &room, audio, 128u);
        assert(energy(audio, 256u) > 0);
    }

    puts("ORCH engine: four instrument families, ADSR, CC11/CC2, note ownership, 16-voice allocation: ok");
    return 0;
}
