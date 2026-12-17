/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_instrument_preset.h"

static const orch_instrument_preset_t s_presets[ORCH_PRESET_COUNT] = {
    {"Violin", ORCH_FAMILY_STRINGS, ORCH_STRING_PROFILE_VIOLIN, {42u,180u,108u,260u}, 48u, 96u, 55u,96u,74u,ORCH_ROLE_UPPER_MELODY,ORCH_ARTICULATION_LEGATO,100u},
    {"Viola", ORCH_FAMILY_STRINGS, ORCH_STRING_PROFILE_VIOLA, {55u,190u,108u,280u}, 56u, 96u, 48u,84u,64u,ORCH_ROLE_INNER_HARMONY,ORCH_ARTICULATION_LEGATO,100u},
    {"Cello", ORCH_FAMILY_STRINGS, ORCH_STRING_PROFILE_CELLO, {70u,210u,112u,340u}, 68u, 96u, 36u,72u,54u,ORCH_ROLE_COUNTERLINE,ORCH_ARTICULATION_LEGATO,100u},
    {"Contrabass", ORCH_FAMILY_STRINGS, ORCH_STRING_PROFILE_CONTRABASS, {95u,240u,110u,420u}, 78u, 96u, 28u,60u,43u,ORCH_ROLE_LOW_FOUNDATION,ORCH_ARTICULATION_LEGATO,100u},
    {"Pizzicato Strings", ORCH_FAMILY_STRINGS, ORCH_STRING_PROFILE_VIOLIN, {2u,170u,0u,35u}, 58u, 96u, 36u,88u,60u,ORCH_ROLE_INNER_HARMONY,ORCH_ARTICULATION_PIZZICATO,55u},
    {"Flute", ORCH_FAMILY_WOODWINDS, ORCH_WIND_PROFILE_FLUTE, {18u,100u,112u,160u}, 42u, 100u, 60u,96u,78u,ORCH_ROLE_BREATHING_LINE,ORCH_ARTICULATION_LEGATO,100u},
    {"Piccolo", ORCH_FAMILY_WOODWINDS, ORCH_WIND_PROFILE_PICCOLO, {10u,90u,110u,130u}, 38u, 100u, 72u,108u,90u,ORCH_ROLE_UPPER_MELODY,ORCH_ARTICULATION_LEGATO,100u},
    {"Oboe", ORCH_FAMILY_WOODWINDS, ORCH_WIND_PROFILE_OBOE, {24u,130u,114u,190u}, 50u, 108u, 58u,91u,74u,ORCH_ROLE_BREATHING_LINE,ORCH_ARTICULATION_LEGATO,100u},
    {"Clarinet", ORCH_FAMILY_WOODWINDS, ORCH_WIND_PROFILE_CLARINET, {20u,120u,112u,180u}, 60u, 100u, 50u,91u,69u,ORCH_ROLE_BREATHING_LINE,ORCH_ARTICULATION_LEGATO,100u},
    {"Bassoon", ORCH_FAMILY_WOODWINDS, ORCH_WIND_PROFILE_BASSOON, {35u,160u,114u,230u}, 72u, 108u, 34u,76u,55u,ORCH_ROLE_COUNTERLINE,ORCH_ARTICULATION_LEGATO,100u},
    {"French Horn", ORCH_FAMILY_BRASS, ORCH_BRASS_PROFILE_HORN, {35u,150u,116u,230u}, 46u, 110u, 41u,82u,62u,ORCH_ROLE_BRASS_SUPPORT,ORCH_ARTICULATION_LEGATO,100u},
    {"Trumpet", ORCH_FAMILY_BRASS, ORCH_BRASS_PROFILE_TRUMPET, {22u,120u,112u,180u}, 54u, 112u, 55u,88u,72u,ORCH_ROLE_UPPER_MELODY,ORCH_ARTICULATION_MARCATO,82u},
    {"Trombone", ORCH_FAMILY_BRASS, ORCH_BRASS_PROFILE_TROMBONE, {30u,140u,116u,210u}, 66u, 112u, 40u,77u,58u,ORCH_ROLE_BRASS_SUPPORT,ORCH_ARTICULATION_LEGATO,100u},
    {"Tuba", ORCH_FAMILY_BRASS, ORCH_BRASS_PROFILE_TUBA, {48u,180u,118u,280u}, 76u, 116u, 28u,65u,45u,ORCH_ROLE_LOW_FOUNDATION,ORCH_ARTICULATION_LEGATO,100u},
    {"Timpani", ORCH_FAMILY_PERCUSSION, ORCH_PERCUSSION_PROFILE_TIMPANI, {2u,280u,0u,45u}, 62u, 96u, 36u,60u,48u,ORCH_ROLE_PERCUSSIVE_ACCENT,ORCH_ARTICULATION_MARCATO,45u},
    {"Concert Snare", ORCH_FAMILY_PERCUSSION, ORCH_PERCUSSION_PROFILE_SNARE, {1u,190u,0u,30u}, 58u, 96u, 38u,76u,57u,ORCH_ROLE_PERCUSSIVE_ACCENT,ORCH_ARTICULATION_MARCATO,35u},
    {"Bass Drum", ORCH_FAMILY_PERCUSSION, ORCH_PERCUSSION_PROFILE_BASS_DRUM, {1u,320u,0u,60u}, 64u, 96u, 24u,52u,36u,ORCH_ROLE_PERCUSSIVE_ACCENT,ORCH_ARTICULATION_MARCATO,30u},
    {"Suspended Cymbal", ORCH_FAMILY_PERCUSSION, ORCH_PERCUSSION_PROFILE_CYMBAL, {1u,1450u,0u,120u}, 70u, 96u, 48u,96u,72u,ORCH_ROLE_PERCUSSIVE_ACCENT,ORCH_ARTICULATION_MARCATO,100u},
    {"Orchestral Triangle", ORCH_FAMILY_PERCUSSION, ORCH_PERCUSSION_PROFILE_TRIANGLE, {1u,900u,0u,90u}, 56u, 96u, 72u,108u,84u,ORCH_ROLE_PERCUSSIVE_ACCENT,ORCH_ARTICULATION_MARCATO,100u}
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
    engine->part_model_profile[part] = p->model_profile;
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

int orch_preset_route_tonnetz_lane(orch_tonnetz_config_t *config,
                                   uint8_t lane, uint8_t part,
                                   orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!config || !p || lane >= ORCH_TONNETZ_LANES ||
        part >= ORCH_MAX_PARTS) return 0;
    /* All arguments are validated before mutating the shared configuration. */
    if (!orch_tonnetz_set_lane_range(config, lane, p->range_low,
                                     p->range_high, p->range_center)) return 0;
    if (!orch_tonnetz_set_lane_role(config, lane, p->role)) return 0;
    return orch_tonnetz_set_lane_part(config, lane, part);
}


/* Scale an event duration without overflowing the 32-bit product.
 * This is preparation-time arithmetic; the audio callback is unaffected. */
static uint32_t scale_duration_percent(uint32_t duration, uint32_t percent)
{
    return (duration / 100u) * percent +
           ((duration % 100u) * percent) / 100u;
}

int orch_preset_prepare_event(orch_event_t *event, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    uint32_t gate;
    if (!event || !p || event->part >= ORCH_MAX_PARTS) return 0;
    /* A changed preset must never invalidate a paired release event. */
    if (event->type == ORCH_EVENT_NOTE_OFF) return 1;
    if (event->type != ORCH_EVENT_NOTE_ON ||
        event->pitch < p->range_low || event->pitch > p->range_high)
        return 0;
    event->articulation = (uint8_t)p->default_articulation;
    gate = p->articulation_gate_percent;
    if (gate > 100u) gate = 100u;
    event->duration_frames = scale_duration_percent(event->duration_frames, gate);
    event->duration_ticks = scale_duration_percent(event->duration_ticks, gate);
    return 1;
}

int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!p || !orch_preset_apply(engine, part, id)) return 0;
    return orch_engine_note_on_articulated(engine, note_id, pitch, velocity,
                                           part, 0xffu, p->family,
                                           p->default_articulation);
}
