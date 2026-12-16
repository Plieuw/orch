/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_ENGINE_H
#define ORCH_ENGINE_H

#include <stdint.h>
#include "orch_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ORCH_MAX_VOICES 16u
#define ORCH_MAX_PARTS 8u
#define ORCH_SAMPLE_RATE 44100u
#define ORCH_Q15_ONE 32767

typedef enum {
    ORCH_FAMILY_STRINGS = 0,
    ORCH_FAMILY_WOODWINDS,
    ORCH_FAMILY_BRASS,
    ORCH_FAMILY_CONTINUO,
    ORCH_FAMILY_PERCUSSION,
    ORCH_FAMILY_COUNT
} orch_family_t;

typedef enum {
    ORCH_TONE_BOWED = 0,
    ORCH_TONE_FLUTE,
    ORCH_TONE_REED,
    ORCH_TONE_BRASS,
    ORCH_TONE_HARP,
    ORCH_TONE_HARPSICHORD,
    ORCH_TONE_PERCUSSION,
    ORCH_TONE_COUNT
} orch_tone_model_t;

typedef enum {
    ORCH_ARTICULATION_NORMAL = 0,
    ORCH_ARTICULATION_LEGATO,
    ORCH_ARTICULATION_DETACHE,
    ORCH_ARTICULATION_MARCATO,
    ORCH_ARTICULATION_TREMOLO,
    ORCH_ARTICULATION_PIZZICATO,
    ORCH_ARTICULATION_COUNT
} orch_articulation_t;

typedef enum {
    ORCH_ENV_OFF = 0,
    ORCH_ENV_ATTACK,
    ORCH_ENV_DECAY,
    ORCH_ENV_SUSTAIN,
    ORCH_ENV_RELEASE
} orch_env_stage_t;

typedef struct {
    uint16_t attack_ms;
    uint16_t decay_ms;
    uint8_t sustain;
    uint16_t release_ms;
} orch_adsr_t;

typedef struct {
    uint32_t note_id;
    uint32_t phase;
    uint32_t phase_inc;
    uint32_t noise;
    uint32_t noise_phase;
    uint32_t age;
    uint32_t env_level;
    uint32_t env_step;
    uint16_t pitch;
    uint8_t velocity;
    uint8_t part;
    uint8_t family;
    uint8_t tone_model;
    uint8_t percussion_body;
    uint8_t percussion_noise;
    uint8_t percussion_brightness;
    uint32_t scan_phase_inc;
    uint8_t articulation;
    uint8_t ornament;
    uint8_t pan;
    uint8_t expression;
    uint8_t breath;
    uint8_t stage;
    uint8_t active;
} orch_voice_t;

typedef struct {
    orch_voice_t voices[ORCH_MAX_VOICES];
    orch_adsr_t adsr[ORCH_FAMILY_COUNT];
    orch_adsr_t part_adsr[ORCH_MAX_PARTS];
    uint8_t part_family[ORCH_MAX_PARTS];
    uint8_t part_tone_model[ORCH_MAX_PARTS];
    uint8_t part_expression[ORCH_MAX_PARTS];
    uint8_t part_breath[ORCH_MAX_PARTS];
    uint8_t part_articulation[ORCH_MAX_PARTS];
    uint8_t part_pan[ORCH_MAX_PARTS];
    uint32_t age_counter;
    uint32_t voice_steals;
    uint32_t rejected_notes;
} orch_engine_t;

void orch_engine_init(orch_engine_t *engine);
void orch_engine_set_adsr(orch_engine_t *engine, orch_family_t family,
                          const orch_adsr_t *adsr);
void orch_engine_set_part_pan(orch_engine_t *engine, uint8_t part, uint8_t pan);
void orch_engine_set_part_articulation(orch_engine_t *engine, uint8_t part,
                                       orch_articulation_t articulation);
int orch_engine_note_on(orch_engine_t *engine, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_family_t family);
int orch_engine_note_on_tone(orch_engine_t *engine, uint32_t note_id,
                             uint8_t pitch, uint8_t velocity, uint8_t part,
                             orch_family_t family, orch_tone_model_t tone);
int orch_engine_note_on_percussion(orch_engine_t *engine, uint32_t note_id,
                                   uint8_t pitch, uint8_t velocity, uint8_t part,
                                   uint8_t body, uint8_t noise, uint8_t brightness);
void orch_engine_note_off(orch_engine_t *engine, uint32_t note_id);
/* Apply a scheduled MIDI/sequence/ARP event using the part preset. */
int orch_engine_apply_event(orch_engine_t *engine, const orch_event_t *event);
void orch_engine_control_change(orch_engine_t *engine, uint8_t part,
                                uint8_t controller, uint8_t value);
void orch_engine_all_notes_off(orch_engine_t *engine, uint8_t part);
void orch_engine_render(orch_engine_t *engine, int16_t *stereo_out,
                        uint16_t frames);
uint8_t orch_engine_active_voices(const orch_engine_t *engine);

#ifdef __cplusplus
}
#endif
#endif
