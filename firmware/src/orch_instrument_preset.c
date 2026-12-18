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


static uint32_t scale_duration_percent(uint32_t duration, uint32_t percent);

/* Four-cell performance tables are deliberately compact and immutable.
 * They alter phrasing/energy, never the Tonnetz pitches or step positions.
 * Order/lift are exposed to the ARP adapter; velocity/gate are applied by
 * orch_preset_shape_phrase_event(). */
static const orch_instrument_phrase_profile_t s_phrase_profiles[ORCH_PRESET_COUNT] = {
 /* seq vel, arp vel, seq gate, arp gate, accents[4], order[4], lift[4] */
 {104,100,96,88,{0,8,3,6},{0,1,2,1},{0,0,1,0}}, /* violin */
 {100,96,94,86,{0,5,2,4},{0,2,1,2},{0,0,0,0}}, /* viola */
 {98,94,92,84,{0,7,2,5},{0,1,2,1},{0,0,1,0}}, /* cello */
 {96,92,90,82,{0,6,2,4},{0,2,1,2},{0,0,0,0}}, /* contrabass */
 {112,108,52,48,{12,0,8,0},{0,2,1,2},{0,0,0,0}}, /* pizzicato */
 {98,102,94,90,{0,4,2,6},{0,2,1,2},{0,0,0,1}}, /* flute */
 {102,106,92,88,{0,5,2,8},{0,1,2,1},{0,0,0,1}}, /* piccolo */
 {106,100,96,90,{0,7,3,5},{0,2,1,2},{0,0,0,0}}, /* oboe */
 {96,98,94,88,{0,3,2,5},{0,1,2,1},{0,0,0,1}}, /* clarinet */
 {98,94,92,86,{0,6,2,4},{0,2,1,2},{0,0,0,0}}, /* bassoon */
 {106,100,96,90,{0,8,3,6},{0,0,2,1},{0,1,0,0}}, /* horn */
 {116,108,82,76,{16,4,10,2},{0,0,2,1},{0,1,0,0}}, /* trumpet */
 {108,100,90,84,{0,10,4,7},{0,2,0,1},{0,0,0,0}}, /* trombone */
 {104,96,92,86,{0,8,3,5},{0,0,2,1},{0,0,0,0}}, /* tuba */
 {112,104,45,42,{18,2,10,2},{0,2,1,2},{0,0,0,0}}, /* timpani */
 {118,108,35,32,{20,0,12,0},{0,0,2,1},{0,0,0,0}}, /* concert snare */
 {120,112,30,28,{24,0,8,0},{0,0,0,0},{0,0,0,0}}, /* bass drum */
 {104,100,100,96,{0,4,8,12},{0,1,2,3},{0,0,0,0}}, /* suspended cymbal */
 {108,104,100,96,{0,2,5,9},{0,1,2,3},{0,0,0,0}} /* triangle */
};

const orch_instrument_phrase_profile_t *orch_preset_phrase_profile(orch_preset_id_t id)
{
    if ((unsigned)id >= (unsigned)ORCH_PRESET_COUNT) return 0;
    return &s_phrase_profiles[id];
}

int orch_preset_shape_phrase_event(orch_event_t *event, orch_preset_id_t id,
                                   uint8_t phrase_step)
{
    const orch_instrument_phrase_profile_t *p = orch_preset_phrase_profile(id);
    uint32_t gate;
    uint16_t velocity;
    uint8_t base, accent;
    if (!event || !p || event->part >= ORCH_MAX_PARTS) return 0;
    if (event->type != ORCH_EVENT_NOTE_ON) return 1;
    base = event->source == ORCH_EVENT_SOURCE_ARP ? p->arp_velocity : p->sequence_velocity;
    gate = event->source == ORCH_EVENT_SOURCE_ARP ? p->arp_gate : p->sequence_gate;
    accent = p->phrase_accent[phrase_step & 3u];
    velocity = ((uint16_t)event->velocity * base) / 100u;
    velocity = (uint16_t)(velocity + ((uint16_t)velocity * accent) / 127u);
    event->velocity = (uint8_t)(velocity > 127u ? 127u : velocity);
    if (gate > 100u) gate = 100u;
    event->duration_frames = scale_duration_percent(event->duration_frames, gate);
    event->duration_ticks = scale_duration_percent(event->duration_ticks, gate);
    return 1;
}

int orch_preset_apply_downbeat_accent(orch_event_t *event, orch_preset_id_t id)
{
    uint8_t accent = 0u;
    uint16_t velocity;
    if (!event || !orch_preset_get(id)) return 0;
    if (event->type != ORCH_EVENT_NOTE_ON) return 1;
    switch (id) {
    case ORCH_PRESET_FRENCH_HORN:
        accent = 4u;
        event->articulation = ORCH_ARTICULATION_MARCATO;
        break;
    case ORCH_PRESET_TRUMPET:
        accent = 10u;
        event->articulation = ORCH_ARTICULATION_MARCATO;
        break;
    case ORCH_PRESET_TROMBONE:
        accent = 7u;
        event->articulation = ORCH_ARTICULATION_MARCATO;
        break;
    case ORCH_PRESET_TUBA:
        accent = 3u;
        event->articulation = ORCH_ARTICULATION_MARCATO;
        break;
    default: break;
    }
    velocity = (uint16_t)event->velocity +
               ((uint16_t)event->velocity * accent + 50u) / 100u;
    event->velocity = (uint8_t)(velocity > 127u ? 127u : velocity);
    return 1;
}

const orch_instrument_preset_t *orch_preset_get(orch_preset_id_t id)
{
    if ((unsigned)id >= (unsigned)ORCH_PRESET_COUNT) return 0;
    return &s_presets[id];
}

static int preset_adsr_matches(const orch_adsr_t *a,
                                 const orch_adsr_t *b)
{
    return a->attack_ms == b->attack_ms &&
           a->decay_ms == b->decay_ms &&
           a->sustain == b->sustain &&
           a->release_ms == b->release_ms;
}

static int part_has_active_voice(const orch_engine_t *engine, uint8_t part)
{
    uint8_t i;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        if (engine->voices[i].active && engine->voices[i].part == part)
            return 1;
    return 0;
}

int orch_preset_apply(orch_engine_t *engine, uint8_t part, orch_preset_id_t id)
{
    const orch_instrument_preset_t *p = orch_preset_get(id);
    if (!engine || !p || part >= ORCH_MAX_PARTS) return 0;
    /* Active voices cache their instrument model and articulation. Do not
     * let a preset switch make one score part contain two instruments. An
     * idempotent re-apply is harmless and remains accepted. */
    if (part_has_active_voice(engine, part)) {
        return engine->part_family[part] == (uint8_t)p->family &&
               engine->part_model_profile[part] == p->model_profile &&
               engine->part_breath[part] == p->default_breath &&
               engine->part_pan[part] == p->default_pan &&
               preset_adsr_matches(&engine->part_adsr[part], &p->envelope);
    }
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
    /* NOTE_OFF is paired by note_id and must survive preset changes unchanged. */
    if (event->type != ORCH_EVENT_NOTE_ON) return 1;
    /* Never clamp or octave-shift an impossible instrument note silently. */
    if (event->pitch < p->range_low || event->pitch > p->range_high) return 0;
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
