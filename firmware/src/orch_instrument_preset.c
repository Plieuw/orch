/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_instrument_preset.h"

#define P(n,f,t,pb,pn,pc,a,d,s,r,p,c,lo,hi,role) \
    {n, f, t, pb, pn, pc, {a,d,s,r}, p, c, lo, hi, role}

static const orch_instrument_preset_t s_presets[ORCH_PRESET_COUNT] = {
    /* Strings */
    P("Violin", ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED, 0u,0u,0u, 42u,180u,108u,260u,48u,96u,55u,103u,ORCH_CC2_BOW_ENERGY),
    P("Viola", ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED, 0u,0u,0u, 55u,190u,108u,280u,56u,96u,48u,91u,ORCH_CC2_BOW_ENERGY),
    P("Cello", ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED, 0u,0u,0u, 70u,210u,112u,340u,68u,96u,36u,76u,ORCH_CC2_BOW_ENERGY),
    P("Contrabass", ORCH_FAMILY_STRINGS, ORCH_TONE_BOWED, 0u,0u,0u, 95u,240u,110u,420u,78u,96u,28u,67u,ORCH_CC2_BOW_ENERGY),

    /* Woodwinds */
    P("Flute", ORCH_FAMILY_WOODWINDS, ORCH_TONE_FLUTE, 0u,0u,0u, 18u,100u,112u,160u,42u,100u,60u,96u,ORCH_CC2_AIR),
    P("Piccolo", ORCH_FAMILY_WOODWINDS, ORCH_TONE_FLUTE, 0u,0u,0u, 10u,90u,110u,130u,38u,100u,74u,108u,ORCH_CC2_AIR),
    P("Oboe", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 24u,130u,114u,190u,50u,108u,58u,91u,ORCH_CC2_AIR),
    P("English Horn", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 30u,145u,114u,210u,58u,108u,52u,84u,ORCH_CC2_AIR),
    P("Clarinet", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 20u,120u,112u,180u,60u,100u,50u,94u,ORCH_CC2_AIR),
    P("Bass Clarinet", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 32u,150u,114u,230u,70u,104u,38u,79u,ORCH_CC2_AIR),
    P("Bassoon", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 35u,160u,114u,230u,72u,108u,34u,75u,ORCH_CC2_AIR),
    P("Contrabassoon", ORCH_FAMILY_WOODWINDS, ORCH_TONE_REED, 0u,0u,0u, 55u,190u,112u,300u,80u,108u,24u,60u,ORCH_CC2_AIR),

    /* Brass */
    P("French Horn", ORCH_FAMILY_BRASS, ORCH_TONE_BRASS, 0u,0u,0u, 35u,150u,116u,230u,46u,110u,34u,77u,ORCH_CC2_LIP_PRESSURE),
    P("Trumpet", ORCH_FAMILY_BRASS, ORCH_TONE_BRASS, 0u,0u,0u, 22u,120u,112u,180u,54u,112u,54u,82u,ORCH_CC2_LIP_PRESSURE),
    P("Trombone", ORCH_FAMILY_BRASS, ORCH_TONE_BRASS, 0u,0u,0u, 30u,140u,116u,210u,66u,112u,40u,72u,ORCH_CC2_LIP_PRESSURE),
    P("Bass Trombone", ORCH_FAMILY_BRASS, ORCH_TONE_BRASS, 0u,0u,0u, 42u,165u,116u,250u,74u,112u,34u,67u,ORCH_CC2_LIP_PRESSURE),
    P("Tuba", ORCH_FAMILY_BRASS, ORCH_TONE_BRASS, 0u,0u,0u, 48u,180u,118u,280u,76u,116u,28u,60u,ORCH_CC2_LIP_PRESSURE),

    /* Plucked continuo */
    P("Harp", ORCH_FAMILY_CONTINUO, ORCH_TONE_HARP, 0u,0u,0u, 2u,420u,0u,900u,58u,96u,24u,103u,ORCH_CC2_STRIKE_ENERGY),
    P("Harpsichord", ORCH_FAMILY_CONTINUO, ORCH_TONE_HARPSICHORD, 0u,0u,0u, 1u,260u,0u,180u,64u,96u,36u,96u,ORCH_CC2_STRIKE_ENERGY),

    /* Orchestral percussion */
    P("Timpani", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 100u,22u,18u, 2u,280u,0u,45u,62u,96u,36u,60u,ORCH_CC2_STRIKE_ENERGY),
    P("Concert Snare", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 18u,112u,118u, 1u,190u,0u,30u,58u,96u,35u,50u,ORCH_CC2_STRIKE_ENERGY),
    P("Bass Drum", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 112u,18u,8u, 1u,360u,0u,80u,64u,96u,28u,48u,ORCH_CC2_STRIKE_ENERGY),
    P("Cymbals", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 5u,122u,120u, 1u,900u,0u,1200u,68u,96u,49u,57u,ORCH_CC2_STRIKE_ENERGY),
    P("Triangle", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 3u,124u,127u, 1u,650u,0u,900u,56u,96u,80u,96u,ORCH_CC2_STRIKE_ENERGY),
    P("Tam-tam", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 12u,118u,100u, 1u,1000u,0u,1500u,72u,96u,48u,60u,ORCH_CC2_STRIKE_ENERGY),
    P("Tambourine", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 8u,120u,110u, 1u,260u,0u,420u,52u,96u,54u,84u,ORCH_CC2_STRIKE_ENERGY),
    P("Glockenspiel", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 122u,8u,22u, 1u,360u,0u,650u,42u,96u,72u,108u,ORCH_CC2_STRIKE_ENERGY),
    P("Xylophone", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 116u,12u,28u, 1u,300u,0u,520u,48u,96u,60u,96u,ORCH_CC2_STRIKE_ENERGY),
    P("Marimba", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 108u,20u,18u, 1u,380u,0u,600u,58u,96u,45u,88u,ORCH_CC2_STRIKE_ENERGY),
    P("Vibraphone", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 104u,26u,34u, 1u,500u,0u,900u,64u,96u,48u,96u,ORCH_CC2_STRIKE_ENERGY),
    P("Tubular Bells", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 118u,12u,24u, 1u,700u,0u,1100u,70u,96u,60u,84u,ORCH_CC2_STRIKE_ENERGY),
    P("Woodblock", ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION, 72u,58u,70u, 1u,120u,0u,180u,54u,96u,60u,84u,ORCH_CC2_STRIKE_ENERGY)
};


/* GM1 channel-10 keys 35-81 where available; 82-86 are ORCH extensions
   for the orchestral pitched-percussion section. */
static const orch_drum_map_entry_t s_drum_map[] = {
    {35u, ORCH_PRESET_BASS_DRUM}, {36u, ORCH_PRESET_BASS_DRUM},
    {37u, ORCH_PRESET_CONCERT_SNARE}, {38u, ORCH_PRESET_CONCERT_SNARE},
    {40u, ORCH_PRESET_CONCERT_SNARE},
    {41u, ORCH_PRESET_TIMPANI}, {43u, ORCH_PRESET_TIMPANI},
    {45u, ORCH_PRESET_TIMPANI}, {47u, ORCH_PRESET_TIMPANI},
    {48u, ORCH_PRESET_TIMPANI}, {50u, ORCH_PRESET_TIMPANI},
    {49u, ORCH_PRESET_CYMBALS}, {51u, ORCH_PRESET_CYMBALS},
    {52u, ORCH_PRESET_TAMTAM}, {55u, ORCH_PRESET_TAMTAM},
    {57u, ORCH_PRESET_CYMBALS}, {59u, ORCH_PRESET_CYMBALS},
    {54u, ORCH_PRESET_TAMBOURINE},
    {76u, ORCH_PRESET_WOODBLOCK}, {77u, ORCH_PRESET_WOODBLOCK},
    {80u, ORCH_PRESET_TRIANGLE}, {81u, ORCH_PRESET_TRIANGLE},
    {82u, ORCH_PRESET_GLOCKENSPIEL}, {83u, ORCH_PRESET_XYLOPHONE},
    {84u, ORCH_PRESET_MARIMBA}, {85u, ORCH_PRESET_VIBRAPHONE},
    {86u, ORCH_PRESET_TUBULAR_BELLS}
};

const orch_drum_map_entry_t *orch_drum_map_find(uint8_t midi_note)
{
    unsigned i;
    for (i = 0u; i < sizeof(s_drum_map) / sizeof(s_drum_map[0]); ++i)
        if (s_drum_map[i].midi_note == midi_note) return &s_drum_map[i];
    return 0;
}

int orch_drum_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t midi_note,
                      uint8_t velocity, uint8_t part)
{
    const orch_drum_map_entry_t *entry = orch_drum_map_find(midi_note);
    const orch_instrument_preset_t *p;
    if (!engine || !entry || !velocity || part >= ORCH_MAX_PARTS) return 0;
    p = orch_preset_get(entry->preset);
    if (!p) return 0;
    if (!orch_preset_apply(engine, part, entry->preset)) return 0;
    /* MIDI key selects the kit piece; it also supplies the pitched excitation
       point to the compact resonator/source model. */
    return orch_engine_note_on_percussion(engine, note_id, midi_note, velocity,
                                           part, p->percussion_body,
                                           p->percussion_noise,
                                           p->percussion_brightness);
}

int orch_midi_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t midi_channel,
                      uint8_t pitch, uint8_t velocity, uint8_t part,
                      orch_preset_id_t melodic_preset)
{
    if (midi_channel == ORCH_MIDI_CHANNEL_DRUMS)
        return orch_drum_note_on(engine, note_id, pitch, velocity, part);
    return orch_preset_note_on(engine, note_id, pitch, velocity, part, melodic_preset);
}

#undef P

const orch_instrument_preset_t *orch_preset_get(orch_preset_id_t id)
{
    if ((unsigned)id >= (unsigned)ORCH_PRESET_COUNT) return 0;
    return &s_presets[id];
}

int orch_preset_apply(orch_engine_t *engine, uint8_t part, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!engine || !p || part >= ORCH_MAX_PARTS) return 0;
    engine->part_adsr[part] = p->envelope;
    engine->part_family[part] = (uint8_t)p->family;
    engine->part_tone_model[part] = (uint8_t)p->tone_model;
    engine->part_breath[part] = p->default_breath;
    orch_engine_set_part_pan(engine, part, p->default_pan);
    return 1;
}

int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!p || pitch < p->range_low || pitch > p->range_high ||
        !orch_preset_apply(engine, part, id)) return 0;
    if (p->family == ORCH_FAMILY_PERCUSSION)
        return orch_engine_note_on_percussion(engine, note_id, pitch, velocity,
                                              part, p->percussion_body,
                                              p->percussion_noise,
                                              p->percussion_brightness);
    return orch_engine_note_on_tone(engine, note_id, pitch, velocity, part,
                                    p->family, p->tone_model);
}
