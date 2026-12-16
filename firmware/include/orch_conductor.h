/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_CONDUCTOR_H
#define ORCH_CONDUCTOR_H
#include <stdint.h>
#include "orch_engine.h"
#include "orch_instrument_preset.h"
#include "orch_tonnetz.h"
#include "orch_arp_pattern.h"
#include "orch_arp.h"

#define ORCH_CONDUCTOR_QUEUE_CAPACITY 64u
#define ORCH_CONDUCTOR_ROUTE_CAPACITY 32u

typedef enum {
    ORCH_DRUM_PATTERN_ORCHESTRAL = 0,
    ORCH_DRUM_PATTERN_MARCH,
    ORCH_DRUM_PATTERN_TIMPANI,
    ORCH_DRUM_PATTERN_TEXTURE,
    ORCH_DRUM_PATTERN_ROLL,
    ORCH_DRUM_PATTERN_WALTZ,
    ORCH_DRUM_PATTERN_OSTINATO,
    ORCH_DRUM_PATTERN_SYNCOPATED,
    ORCH_DRUM_PATTERN_PROCESSIONAL,
    ORCH_DRUM_PATTERN_MALLET,
    ORCH_DRUM_PATTERN_BELLS,
    ORCH_DRUM_PATTERN_TIMPANI_CADENCE,
    ORCH_DRUM_PATTERN_CYMBAL_SWELL,
    ORCH_DRUM_PATTERN_SNARE_RUDIMENT,
    ORCH_DRUM_PATTERN_CHAMBER,
    ORCH_DRUM_PATTERN_CINEMATIC,
    ORCH_DRUM_PATTERN_COUNT
} orch_drum_pattern_t;

typedef struct {
    uint8_t enabled, section, expression, velocity_scale, last_pitch, active_notes;
} orch_player_state_t;
typedef struct {
    uint8_t enabled, expression, velocity_scale, articulation;
    uint8_t player_mask, divisi_enabled, divisi_cursor;
} orch_section_state_t;
typedef struct {
    uint32_t note_id;
    uint8_t part, active;
} orch_note_route_t;
typedef enum {
    ORCH_PHRASE_OPENING = 0,
    ORCH_PHRASE_CONTINUATION,
    ORCH_PHRASE_RESPONSE,
    ORCH_PHRASE_CLIMAX,
    ORCH_PHRASE_CLOSE
} orch_phrase_role_t;

typedef enum {
    ORCH_PHRASE_TRANSITION_REST = 0,
    ORCH_PHRASE_TRANSITION_RELEASE,
    ORCH_PHRASE_TRANSITION_CARRY,
    ORCH_PHRASE_TRANSITION_TURN,
    ORCH_PHRASE_TRANSITION_ANSWER
} orch_phrase_transition_t;

typedef struct {
    uint8_t enabled;
    uint8_t family;
    uint8_t preset;
    uint8_t active_notes;
    uint8_t active_voices;
    uint8_t expression;
    uint8_t velocity_scale;
    uint8_t section_expression;
    uint8_t section_enabled;
    uint8_t divisi_enabled;
} orch_player_snapshot_t;

typedef struct {
    uint8_t active_voices;
    uint8_t phrase_enabled;
    uint8_t phrase_position;
    uint8_t phrase_length_steps;
    uint8_t phrase_role;
    uint8_t previous_phrase_role;
    uint8_t phrase_transition;
    uint8_t phrase_tension;
    uint8_t phrase_peak_tension;
    uint8_t phrase_memory_tension;
    uint8_t measure_position;
    uint16_t measure_index;
    uint32_t dropped_events;
    uint32_t voice_steals;
    orch_player_snapshot_t players[ORCH_MAX_PARTS];
} orch_conductor_status_t;

typedef struct {
    orch_engine_t engine;
    orch_tonnetz_config_t tonnetz_config;
    orch_tonnetz_state_t tonnetz;
    orch_arp_pattern_config_t arp_config;
    orch_arp_pattern_state_t arp;
    orch_arp_config_t ornament_config;
    orch_arp_state_t ornament;
    orch_preset_id_t part_preset[ORCH_MAX_PARTS];
    uint8_t part_midi_channel[ORCH_MAX_PARTS];
    uint8_t drum_pattern;
    orch_player_state_t players[ORCH_MAX_PARTS];
    orch_section_state_t sections[ORCH_FAMILY_COUNT];
    orch_note_route_t note_routes[ORCH_CONDUCTOR_ROUTE_CAPACITY];
    orch_event_t queue[ORCH_CONDUCTOR_QUEUE_CAPACITY];
    uint8_t queue_count;
    uint8_t arp_enabled;
    uint8_t ornaments_enabled;
    uint8_t arp_steps;
    uint8_t sequence_enabled;
    uint32_t sequence_step_frames;
    uint32_t sequence_step_ticks;
    uint32_t next_sequence_frame;
    uint32_t sequence_tick;
    uint32_t frame;
    uint32_t dropped_events;
    uint32_t next_drum_note_id;
    /* Phrase state is updated once per sequence step, never in the sample loop. */
    uint8_t phrase_enabled;
    uint8_t phrase_length_steps;
    uint8_t phrase_position;
    uint8_t phrase_start, phrase_end;
    uint8_t steps_per_measure, measure_position;
    uint16_t measure_index;
    uint8_t phrase_tension;
    uint8_t phrase_peak_tension;
    uint8_t phrase_harmonic_change;
    uint8_t phrase_role;
    uint8_t previous_phrase_role;
    uint8_t phrase_memory_tension;
    uint8_t phrase_transition;
    uint8_t phrase_gain[ORCH_FAMILY_COUNT];
} orch_conductor_t;

void orch_conductor_init(orch_conductor_t *conductor);
/* Read-only UI/telemetry snapshot; safe for the main/control loop. */
void orch_conductor_get_status(const orch_conductor_t *conductor,
                               orch_conductor_status_t *status);
int orch_conductor_set_part_preset(orch_conductor_t *conductor,uint8_t part,
                                   orch_preset_id_t preset);
void orch_conductor_set_drum_pattern(orch_conductor_t *conductor,orch_drum_pattern_t pattern);
const char *orch_conductor_get_drum_pattern_name(orch_drum_pattern_t pattern);
uint8_t orch_conductor_get_part_midi_channel(const orch_conductor_t *conductor,uint8_t part);
void orch_conductor_set_section_expression(orch_conductor_t *conductor,uint8_t section,uint8_t value);
void orch_conductor_set_section_velocity(orch_conductor_t *conductor,uint8_t section,uint8_t scale);
void orch_conductor_set_section_articulation(orch_conductor_t *conductor,uint8_t section,orch_articulation_t articulation);
void orch_conductor_set_section_enabled(orch_conductor_t *conductor,uint8_t section,uint8_t enabled);
void orch_conductor_set_section_divisi(orch_conductor_t *conductor,uint8_t section,uint8_t enabled);
void orch_conductor_set_player_enabled(orch_conductor_t *conductor,uint8_t part,uint8_t enabled);
void orch_conductor_set_player_expression(orch_conductor_t *conductor,uint8_t part,uint8_t value);
void orch_conductor_set_player_velocity(orch_conductor_t *conductor,uint8_t part,uint8_t scale);
void orch_conductor_set_tonnetz(orch_conductor_t *conductor,const orch_tonnetz_config_t *config);
void orch_conductor_set_sequence(orch_conductor_t *conductor,uint8_t enabled,
                                 uint32_t step_frames,uint32_t step_ticks);
void orch_conductor_set_phrasing(orch_conductor_t *conductor,uint8_t enabled,
                                 uint8_t phrase_length_steps);
void orch_conductor_set_meter(orch_conductor_t *conductor,uint8_t steps_per_measure);
void orch_conductor_set_arp_steps(orch_conductor_t *conductor,uint8_t steps);
void orch_conductor_set_arp(orch_conductor_t *conductor,uint8_t enabled,
                            const orch_arp_pattern_config_t *config);
void orch_conductor_set_ornaments(orch_conductor_t *conductor,uint8_t enabled,
                                  const orch_arp_config_t *config);
uint8_t orch_conductor_sequence_step(orch_conductor_t *conductor,
                                     uint32_t frame,uint32_t tick,
                                     uint32_t step_frames,uint32_t step_ticks);
int orch_conductor_schedule(orch_conductor_t *conductor,const orch_event_t *event);
void orch_conductor_control_change(orch_conductor_t *conductor,uint8_t part,
                                   uint8_t controller,uint8_t value);
void orch_conductor_all_notes_off(orch_conductor_t *conductor,uint8_t part);
/* Renders audio while applying queued events at their exact sample frame. */
void orch_conductor_render(orch_conductor_t *conductor,int16_t *stereo_out,
                           uint16_t frames);
#endif
