/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_INSTRUMENT_PRESET_H
#define ORCH_INSTRUMENT_PRESET_H
#include "orch_engine.h"
#include "orch_tonnetz.h"

typedef enum {
    ORCH_PRESET_VIOLIN = 0, ORCH_PRESET_VIOLA, ORCH_PRESET_CELLO,
    ORCH_PRESET_CONTRABASS, ORCH_PRESET_PIZZICATO_STRINGS,
    ORCH_PRESET_FLUTE, ORCH_PRESET_PICCOLO, ORCH_PRESET_OBOE,
    ORCH_PRESET_CLARINET, ORCH_PRESET_BASSOON,
    ORCH_PRESET_FRENCH_HORN, ORCH_PRESET_TRUMPET,
    ORCH_PRESET_TROMBONE, ORCH_PRESET_TUBA,
    ORCH_PRESET_TIMPANI, ORCH_PRESET_CONCERT_SNARE,
    ORCH_PRESET_BASS_DRUM, ORCH_PRESET_SUSPENDED_CYMBAL,
    ORCH_PRESET_ORCHESTRAL_TRIANGLE,
    ORCH_PRESET_COUNT
} orch_preset_id_t;

typedef struct {
    const char *name;
    orch_family_t family;
    uint8_t model_profile;
    orch_adsr_t envelope;
    uint8_t default_pan;
    uint8_t default_breath;
    uint8_t range_low;
    uint8_t range_high;
    uint8_t range_center;
    orch_part_role_t role;
    orch_articulation_t default_articulation;
    uint8_t articulation_gate_percent;
} orch_instrument_preset_t;

const orch_instrument_preset_t *orch_preset_get(orch_preset_id_t id);
int orch_preset_apply(orch_engine_t *engine, uint8_t part, orch_preset_id_t id);
/* NOTE_ON outside the selected instrument's range is rejected, never folded
 * or silently clamped. NOTE_OFF always passes unchanged to preserve ownership. */
int orch_preset_prepare_event(orch_event_t *event, orch_preset_id_t id);
/* Apply preset register and role to one lane. */
int orch_preset_apply_tonnetz_range(orch_tonnetz_config_t *config,
                                    uint8_t lane, orch_preset_id_t id);
/* Atomically bind a Tonnetz lane to a part and apply that part's preset range. */
int orch_preset_route_tonnetz_lane(orch_tonnetz_config_t *config,
                                   uint8_t lane, uint8_t part,
                                   orch_preset_id_t id);
int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id);
#endif
