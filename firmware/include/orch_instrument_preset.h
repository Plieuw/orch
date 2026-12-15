/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_INSTRUMENT_PRESET_H
#define ORCH_INSTRUMENT_PRESET_H
#include "orch_engine.h"

typedef enum {
    ORCH_PRESET_VIOLIN = 0, ORCH_PRESET_VIOLA, ORCH_PRESET_CELLO,
    ORCH_PRESET_CONTRABASS, ORCH_PRESET_PIZZICATO_STRINGS,
    ORCH_PRESET_FLUTE, ORCH_PRESET_PICCOLO, ORCH_PRESET_OBOE,
    ORCH_PRESET_CLARINET, ORCH_PRESET_BASSOON,
    ORCH_PRESET_FRENCH_HORN, ORCH_PRESET_TRUMPET,
    ORCH_PRESET_TROMBONE, ORCH_PRESET_TUBA,
    ORCH_PRESET_TIMPANI, ORCH_PRESET_CONCERT_SNARE,
    ORCH_PRESET_COUNT
} orch_preset_id_t;

typedef struct {
    const char *name;
    orch_family_t family;
    orch_adsr_t envelope;
    uint8_t default_pan;
    uint8_t default_breath;
} orch_instrument_preset_t;

const orch_instrument_preset_t *orch_preset_get(orch_preset_id_t id);
int orch_preset_apply(orch_engine_t *engine, uint8_t part, orch_preset_id_t id);
int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id);
#endif
