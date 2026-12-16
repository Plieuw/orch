/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_INSTRUMENT_PRESET_H
#define ORCH_INSTRUMENT_PRESET_H
#include "orch_engine.h"

typedef enum {
    ORCH_PRESET_VIOLIN = 0,
    ORCH_PRESET_VIOLA,
    ORCH_PRESET_CELLO,
    ORCH_PRESET_CONTRABASS,

    ORCH_PRESET_FLUTE,
    ORCH_PRESET_PICCOLO,
    ORCH_PRESET_OBOE,
    ORCH_PRESET_ENGLISH_HORN,
    ORCH_PRESET_CLARINET,
    ORCH_PRESET_BASS_CLARINET,
    ORCH_PRESET_BASSOON,
    ORCH_PRESET_CONTRABASSOON,

    ORCH_PRESET_FRENCH_HORN,
    ORCH_PRESET_TRUMPET,
    ORCH_PRESET_TROMBONE,
    ORCH_PRESET_BASS_TROMBONE,
    ORCH_PRESET_TUBA,

    ORCH_PRESET_HARP,
    ORCH_PRESET_HARPSICHORD,

    ORCH_PRESET_TIMPANI,
    ORCH_PRESET_CONCERT_SNARE,
    ORCH_PRESET_BASS_DRUM,
    ORCH_PRESET_CYMBALS,
    ORCH_PRESET_TRIANGLE,
    ORCH_PRESET_TAMTAM,
    ORCH_PRESET_TAMBOURINE,
    ORCH_PRESET_GLOCKENSPIEL,
    ORCH_PRESET_XYLOPHONE,
    ORCH_PRESET_MARIMBA,
    ORCH_PRESET_VIBRAPHONE,
    ORCH_PRESET_TUBULAR_BELLS,
    ORCH_PRESET_WOODBLOCK,
    ORCH_PRESET_COUNT
} orch_preset_id_t;

typedef enum {
    ORCH_CC2_BOW_ENERGY = 0,
    ORCH_CC2_AIR,
    ORCH_CC2_LIP_PRESSURE,
    ORCH_CC2_STRIKE_ENERGY
} orch_cc2_role_t;

typedef struct {
    const char *name;
    orch_family_t family;
    orch_tone_model_t tone_model;
    uint8_t percussion_body;
    uint8_t percussion_noise;
    uint8_t percussion_brightness;
    orch_adsr_t envelope;
    uint8_t default_pan;
    uint8_t default_breath;
    uint8_t range_low;
    uint8_t range_high;
    orch_cc2_role_t cc2_role;
} orch_instrument_preset_t;

/* MIDI channel numbers are zero-based here: channel 10 is value 9. */
#define ORCH_MIDI_CHANNEL_DRUMS 9u
#define ORCH_DRUM_NOTE_MIN 35u
#define ORCH_DRUM_NOTE_MAX 86u

typedef struct {
    uint8_t midi_note;
    orch_preset_id_t preset;
} orch_drum_map_entry_t;

const orch_instrument_preset_t *orch_preset_get(orch_preset_id_t id);
const orch_drum_map_entry_t *orch_drum_map_find(uint8_t midi_note);
int orch_drum_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t midi_note,
                      uint8_t velocity, uint8_t part);
int orch_midi_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t midi_channel,
                      uint8_t pitch, uint8_t velocity, uint8_t part,
                      orch_preset_id_t melodic_preset);
int orch_preset_apply(orch_engine_t *engine, uint8_t part, orch_preset_id_t id);
int orch_preset_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_preset_id_t id);
#endif
