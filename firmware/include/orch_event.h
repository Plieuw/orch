/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_EVENT_H
#define ORCH_EVENT_H
#include <stdint.h>
typedef enum { ORCH_EVENT_NOTE_ON=0, ORCH_EVENT_NOTE_OFF=1 } orch_event_type_t;
typedef enum { ORCH_EVENT_SOURCE_MIDI=0, ORCH_EVENT_SOURCE_SEQUENCE,
 ORCH_EVENT_SOURCE_TONNETZ, ORCH_EVENT_SOURCE_ARP } orch_event_source_t;
/* Shared event semantics. TRILL describes generated pitch alternation; the
   engine treats it as normal excitation because the notes already encode it. */
typedef enum {
 ORCH_EVENT_ARTIC_NONE=0, ORCH_EVENT_ARTIC_LEGATO,
 ORCH_EVENT_ARTIC_DETACHE, ORCH_EVENT_ARTIC_MARCATO,
 ORCH_EVENT_ARTIC_TREMOLO, ORCH_EVENT_ARTIC_PIZZICATO,
 ORCH_EVENT_ARTIC_TRILL
} orch_event_articulation_t;
typedef enum { ORCH_EVENT_ORNAMENT_NONE=0, ORCH_EVENT_ORNAMENT_LEGATO,
 ORCH_EVENT_ORNAMENT_TRILL, ORCH_EVENT_ORNAMENT_TREMOLO } orch_event_ornament_t;
typedef struct {
 uint8_t type, source, pitch, velocity, part, section, player, articulation, ornament;
 uint32_t target_frame, musical_tick, duration_frames, duration_ticks;
 uint32_t source_event_id, parent_event_id, note_id;
} orch_event_t;
#endif
