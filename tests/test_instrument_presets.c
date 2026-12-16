/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "orch_instrument_preset.h"

int main(void)
{
    orch_engine_t engine;
    unsigned i;
    unsigned family_count[ORCH_FAMILY_COUNT] = {0u};
    const orch_instrument_preset_t *p;

    assert(ORCH_PRESET_COUNT == 32);
    orch_engine_init(&engine);

    for (i = 0u; i < (unsigned)ORCH_PRESET_COUNT; ++i) {
        p = orch_preset_get((orch_preset_id_t)i);
        assert(p != 0);
        assert(p->name != 0);
        assert(p->range_low < p->range_high);
        assert(p->family < ORCH_FAMILY_COUNT);
        assert(p->cc2_role <= ORCH_CC2_STRIKE_ENERGY);
        ++family_count[p->family];
    }
    assert(orch_preset_get((orch_preset_id_t)ORCH_PRESET_COUNT) == 0);

    assert(family_count[ORCH_FAMILY_STRINGS] == 4u);
    assert(family_count[ORCH_FAMILY_WOODWINDS] == 8u);
    assert(family_count[ORCH_FAMILY_BRASS] == 5u);
    assert(family_count[ORCH_FAMILY_CONTINUO] == 2u);
    assert(family_count[ORCH_FAMILY_PERCUSSION] == 13u);

    p = orch_preset_get(ORCH_PRESET_ENGLISH_HORN);
    assert(p && p->family == ORCH_FAMILY_WOODWINDS);
    assert(p->cc2_role == ORCH_CC2_AIR);
    assert(p->tone_model == ORCH_TONE_REED);
    p = orch_preset_get(ORCH_PRESET_FLUTE);
    assert(p && p->tone_model == ORCH_TONE_FLUTE);
    p = orch_preset_get(ORCH_PRESET_BASS_TROMBONE);
    assert(p && p->family == ORCH_FAMILY_BRASS);
    assert(p->cc2_role == ORCH_CC2_LIP_PRESSURE);
    p = orch_preset_get(ORCH_PRESET_HARPSICHORD);
    assert(p && p->family == ORCH_FAMILY_CONTINUO);
    assert(p->envelope.sustain == 0u);
    assert(p->tone_model == ORCH_TONE_HARPSICHORD);
    p = orch_preset_get(ORCH_PRESET_HARP);
    assert(p && p->tone_model == ORCH_TONE_HARP);
    p = orch_preset_get(ORCH_PRESET_TIMPANI);
    assert(p && p->cc2_role == ORCH_CC2_STRIKE_ENERGY);
    assert(p->tone_model == ORCH_TONE_PERCUSSION);
    assert(p->percussion_body > p->percussion_noise);
    assert(p->percussion_noise == 0u); 
    p = orch_preset_get(ORCH_PRESET_CONCERT_SNARE);
    assert(p && p->tone_model == ORCH_TONE_PERCUSSION);
    assert(p->percussion_noise > p->percussion_body);
    p = orch_preset_get(ORCH_PRESET_TRIANGLE);
    assert(p && p->tone_model == ORCH_TONE_PERCUSSION);
    assert(p->percussion_brightness == 127u);
    p = orch_preset_get(ORCH_PRESET_GLOCKENSPIEL);
    assert(p && p->percussion_noise == 0u);
    p = orch_preset_get(ORCH_PRESET_CYMBALS);
    assert(p && p->percussion_noise > 0u);

    assert(orch_preset_apply(&engine, 0u, ORCH_PRESET_VIOLIN));
    assert(engine.part_family[0] == ORCH_FAMILY_STRINGS);
    assert(orch_preset_note_on(&engine, 1u, 60u, 100u, 0u, ORCH_PRESET_VIOLIN));
    assert(!orch_preset_note_on(&engine, 2u, 40u, 100u, 1u, ORCH_PRESET_VIOLIN));
    assert(!orch_preset_note_on(&engine, 3u, 60u, 100u, 1u,
                                (orch_preset_id_t)ORCH_PRESET_COUNT));
    assert(orch_engine_active_voices(&engine) == 1u);

    assert(orch_preset_note_on(&engine, 4u, 72u, 100u, 2u, ORCH_PRESET_HARPSICHORD));
    assert(engine.voices[1].family == ORCH_FAMILY_CONTINUO);
    assert(engine.voices[1].tone_model == ORCH_TONE_HARPSICHORD);
    assert(!orch_preset_note_on(&engine, 5u, 110u, 100u, 2u, ORCH_PRESET_HARPSICHORD));

    /* Channel 10 is a note-mapped drum kit, not a melodic program change. */
    assert(orch_drum_map_find(36u)->preset == ORCH_PRESET_BASS_DRUM);
    assert(orch_drum_map_find(38u)->preset == ORCH_PRESET_CONCERT_SNARE);
    assert(orch_drum_map_find(54u)->preset == ORCH_PRESET_TAMBOURINE);
    assert(orch_drum_map_find(81u)->preset == ORCH_PRESET_TRIANGLE);
    assert(orch_drum_map_find(82u)->preset == ORCH_PRESET_GLOCKENSPIEL);
    assert(orch_drum_map_find(86u)->preset == ORCH_PRESET_TUBULAR_BELLS);
    assert(orch_drum_map_find(34u) == 0);
    assert(orch_drum_map_find(39u) == 0); /* GM hand clap not in this orchestra kit */

    assert(orch_midi_note_on(&engine, 6u, ORCH_MIDI_CHANNEL_DRUMS,
                             36u, 100u, 3u, ORCH_PRESET_VIOLIN));
    assert(engine.voices[2].family == ORCH_FAMILY_PERCUSSION);
    assert(engine.voices[2].tone_model == ORCH_TONE_PERCUSSION);
    assert(engine.voices[2].percussion_body == 112u);
    assert(engine.voices[2].percussion_noise == 18u);
    assert(engine.voices[2].pitch == 36u);
    assert(orch_midi_note_on(&engine, 7u, 0u, 60u, 100u, 4u,
                             ORCH_PRESET_VIOLIN));
    assert(engine.voices[3].family == ORCH_FAMILY_STRINGS);
    assert(!orch_midi_note_on(&engine, 8u, ORCH_MIDI_CHANNEL_DRUMS,
                              39u, 100u, 3u, ORCH_PRESET_VIOLIN));
    assert(orch_midi_note_on(&engine, 9u, ORCH_MIDI_CHANNEL_DRUMS,
                             38u, 90u, 3u, ORCH_PRESET_VIOLIN));
    assert(engine.voices[4].tone_model == ORCH_TONE_PERCUSSION);
    assert(engine.voices[4].percussion_noise == 112u);

    /* Dual wavetable: body follows pitch phase; noise has an independent,
       deterministic phase and does not call the per-sample PRNG. */
    {
        int16_t audio[64];
        uint32_t before = engine.voices[4].noise_phase;
        orch_engine_render(&engine, audio, 32u);
        assert(engine.voices[4].noise_phase == before + (uint32_t)(0x6d2b79f5u * 32u));
    }

    /* Family scans have precomputed phase increments and respond to CC2. */
    {
        const orch_tone_model_t models[] = { ORCH_TONE_BOWED, ORCH_TONE_FLUTE,
            ORCH_TONE_REED, ORCH_TONE_BRASS, ORCH_TONE_HARP, ORCH_TONE_HARPSICHORD };
        unsigned m;
        for (m=0u;m<sizeof(models)/sizeof(models[0]);++m) {
            orch_engine_t soft,strong;
            int16_t a[32],b[32];
            unsigned different=0u,j;
            uint32_t before;
            orch_family_t family = models[m]==ORCH_TONE_BOWED ? ORCH_FAMILY_STRINGS :
                models[m]==ORCH_TONE_BRASS ? ORCH_FAMILY_BRASS :
                (models[m]==ORCH_TONE_HARP || models[m]==ORCH_TONE_HARPSICHORD) ?
                ORCH_FAMILY_CONTINUO : ORCH_FAMILY_WOODWINDS;
            orch_engine_init(&soft); orch_engine_init(&strong);
            assert(orch_engine_note_on_tone(&soft,300u+m,60u,110u,0u,family,models[m]));
            assert(orch_engine_note_on_tone(&strong,300u+m,60u,110u,0u,family,models[m]));
            orch_engine_control_change(&soft,0u,2u,0u);
            orch_engine_control_change(&strong,0u,2u,127u);
            before=strong.voices[0].noise_phase;
            orch_engine_render(&soft,a,16u); orch_engine_render(&strong,b,16u);
            assert(strong.voices[0].noise_phase==before+strong.voices[0].scan_phase_inc*16u);
            for(j=0u;j<32u;++j)if(a[j]!=b[j])++different;
            assert(different>0u);
        }
    }

    /* Articulation state changes the shared dual-scan performance layer. */
    {
        orch_engine_t strings;
        orch_engine_init(&strings);
        orch_engine_set_part_articulation(&strings, 0u, ORCH_ARTICULATION_PIZZICATO);
        assert(orch_engine_note_on_tone(&strings, 401u, 60u, 100u, 0u,
                                        ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED));
        assert(strings.voices[0].articulation == ORCH_ARTICULATION_PIZZICATO);
        orch_engine_set_part_articulation(&strings, 0u, ORCH_ARTICULATION_TREMOLO);
        assert(strings.voices[0].articulation == ORCH_ARTICULATION_TREMOLO);
        orch_engine_set_part_articulation(&strings, 0u, ORCH_ARTICULATION_MARCATO);
        assert(strings.voices[0].articulation == ORCH_ARTICULATION_MARCATO);
        orch_engine_set_part_articulation(&strings, 0u, ORCH_ARTICULATION_DETACHE);
        assert(strings.voices[0].articulation == ORCH_ARTICULATION_DETACHE);
    }

    /* Pizzicato must decay to silence even on normally sustaining strings. */
    {
        orch_engine_t pizz;
        int16_t block_audio[128];
        unsigned blocks;
        orch_engine_init(&pizz);
        orch_engine_set_part_articulation(&pizz, 0u, ORCH_ARTICULATION_PIZZICATO);
        assert(orch_engine_note_on_tone(&pizz, 501u, 60u, 100u, 0u,
                                        ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED));
        for (blocks = 0u; blocks < 220u && orch_engine_active_voices(&pizz); ++blocks)
            orch_engine_render(&pizz, block_audio, 64u);
        assert(orch_engine_active_voices(&pizz) == 0u);
    }

    puts("ORCH presets: 32 instruments, channel-10 drum map, tone models and ranges: ok");
    return 0;
}
