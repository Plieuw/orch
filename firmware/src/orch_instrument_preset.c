/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_instrument_preset.h"

static const orch_instrument_preset_t s_presets[ORCH_PRESET_COUNT] = {
    {"Violin", ORCH_FAMILY_STRINGS, {42u,180u,108u,260u}, 48u, 96u, 55u,96u,74u,ORCH_ROLE_UPPER_MELODY},
    {"Viola", ORCH_FAMILY_STRINGS, {55u,190u,108u,280u}, 56u, 96u, 48u,84u,64u,ORCH_ROLE_INNER_HARMONY},
    {"Cello", ORCH_FAMILY_STRINGS, {70u,210u,112u,340u}, 68u, 96u, 36u,72u,54u,ORCH_ROLE_COUNTERLINE},
    {"Contrabass", ORCH_FAMILY_STRINGS, {95u,240u,110u,420u}, 78u, 96u, 28u,60u,43u,ORCH_ROLE_LOW_FOUNDATION},
    {"Pizzicato Strings", ORCH_FAMILY_STRINGS, {2u,170u,0u,35u}, 58u, 96u, 36u,88u,60u,ORCH_ROLE_INNER_HARMONY},
    {"Flute", ORCH_FAMILY_WOODWINDS, {18u,100u,112u,160u}, 42u, 100u, 60u,96u,78u,ORCH_ROLE_BREATHING_LINE},
    {"Piccolo", ORCH_FAMILY_WOODWINDS, {10u,90u,110u,130u}, 38u, 100u, 72u,108u,90u,ORCH_ROLE_UPPER_MELODY},
    {"Oboe", ORCH_FAMILY_WOODWINDS, {24u,130u,114u,190u}, 50u, 108u, 58u,91u,74u,ORCH_ROLE_BREATHING_LINE},
    {"Clarinet", ORCH_FAMILY_WOODWINDS, {20u,120u,112u,180u}, 60u, 100u, 50u,91u,69u,ORCH_ROLE_BREATHING_LINE},
    {"Bassoon", ORCH_FAMILY_WOODWINDS, {35u,160u,114u,230u}, 72u, 108u, 34u,76u,55u,ORCH_ROLE_COUNTERLINE},
    {"French Horn", ORCH_FAMILY_BRASS, {35u,150u,116u,230u}, 46u, 110u, 41u,82u,62u,ORCH_ROLE_BRASS_SUPPORT},
    {"Trumpet", ORCH_FAMILY_BRASS, {22u,120u,112u,180u}, 54u, 112u, 55u,88u,72u,ORCH_ROLE_UPPER_MELODY},
    {"Trombone", ORCH_FAMILY_BRASS, {30u,140u,116u,210u}, 66u, 112u, 40u,77u,58u,ORCH_ROLE_BRASS_SUPPORT},
    {"Tuba", ORCH_FAMILY_BRASS, {48u,180u,118u,280u}, 76u, 116u, 28u,65u,45u,ORCH_ROLE_LOW_FOUNDATION},
    {"Timpani", ORCH_FAMILY_PERCUSSION, {2u,280u,0u,45u}, 62u, 96u, 36u,60u,48u,ORCH_ROLE_PERCUSSIVE_ACCENT},
    {"Concert Snare", ORCH_FAMILY_PERCUSSION, {1u,190u,0u,30u}, 58u, 96u, 38u,76u,57u,ORCH_ROLE_PERCUSSIVE_ACCENT}
};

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
    engine->part_breath[part] = p->default_breath;
    orch_engine_set_part_pan(engine, part, p->default_pan);
    return 1;
}

int orch_preset_apply_tonnetz_range(orch_tonnetz_config_t *config,
                                    uint8_t lane, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!config || !p) return 0;
    if (!orch_tonnetz_set_lane_range(config, lane, p->range_low,
                                     p->range_high, p->range_center)) return 0;
    return orch_tonnetz_set_lane_role(config, lane, p->role);
}

int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!p || !orch_preset_apply(engine, part, id)) return 0;
    return orch_engine_note_on(engine, note_id, pitch, velocity, part, p->family);
}
