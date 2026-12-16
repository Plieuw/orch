/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_UI_H
#define ORCH_UI_H
#include <stdint.h>
#include "orch_conductor.h"

#define ORCH_UI_WIDTH 240u
#define ORCH_UI_HEIGHT 124u

typedef struct {
    void *context;
    void (*fill_rect)(void *context, int16_t x, int16_t y, uint16_t w,
                      uint16_t h, uint16_t color);
    void (*line)(void *context, int16_t x0, int16_t y0, int16_t x1,
                 int16_t y1, uint16_t color);
    void (*text)(void *context, int16_t x, int16_t y, const char *value,
                 uint16_t color);
} orch_ui_display_t;

#define ORCH_UI_COLOR_BG       0x0862u
#define ORCH_UI_COLOR_PANEL    0x10A4u
#define ORCH_UI_COLOR_GOLD     0xD5B2u
#define ORCH_UI_COLOR_IVORY    0xEF1Bu
#define ORCH_UI_COLOR_MUTED    0x9C93u
#define ORCH_UI_COLOR_RED      0xB2A9u
#define ORCH_UI_COLOR_TEAL     0x5D16u
#define ORCH_UI_COLOR_AMBER    0xD4A5u

typedef enum {
    ORCH_UI_HOME = 0,
    ORCH_UI_PART,
    ORCH_UI_ENVELOPE,
    ORCH_UI_PERFORMANCE,
    ORCH_UI_TONNETZ,
    ORCH_UI_SPACE,
    ORCH_UI_PAGE_COUNT
} orch_ui_page_t;

typedef enum {
    ORCH_UI_TONNETZ_SEQUENCE = 0,
    ORCH_UI_TONNETZ_ARP
} orch_ui_tonnetz_focus_t;

typedef struct {
    uint8_t page;
    uint8_t selected_player;
    uint8_t selected_tonnetz_step;
    uint8_t tonnetz_focus;
} orch_ui_state_t;

typedef struct {
    const char *title;
    const char *encoder[4];
    const char *footer;
} orch_ui_page_info_t;

typedef struct {
    orch_ui_state_t state;
    orch_conductor_status_t conductor;
    orch_adsr_t selected_adsr;
    uint8_t tonnetz_root;
    uint8_t tonnetz_minor;
    uint8_t tonnetz_step_count;
    orch_tonnetz_step_t selected_step;
    uint8_t arp_mode;
    uint8_t arp_gate;
    uint8_t arp_octave_span;
    uint16_t arp_step_ticks;
    uint8_t selected_excitation;
    uint8_t selected_articulation;
    uint8_t selected_midi_channel;
    uint8_t selected_pan;
} orch_ui_snapshot_t;

/* UI navigation/model only: no display, audio callback or heap dependency. */
const orch_ui_page_info_t *orch_ui_get_page_info(orch_ui_page_t page,
                                                  orch_ui_tonnetz_focus_t focus);
void orch_ui_init(orch_ui_state_t *ui);
void orch_ui_set_page(orch_ui_state_t *ui, orch_ui_page_t page);
void orch_ui_step_page(orch_ui_state_t *ui, int8_t direction);
void orch_ui_select_player(orch_ui_state_t *ui, int8_t direction);
void orch_ui_select_tonnetz_step(orch_ui_state_t *ui, uint8_t step,
                                 uint8_t step_count);
void orch_ui_set_tonnetz_focus(orch_ui_state_t *ui,
                               orch_ui_tonnetz_focus_t focus);
void orch_ui_read(const orch_ui_state_t *ui,
                  const orch_conductor_t *conductor,
                  orch_ui_snapshot_t *snapshot);
/* Draw one 240x124 scene through platform callbacks from the UI loop. */
void orch_ui_render(const orch_ui_snapshot_t *snapshot,
                    const orch_ui_display_t *display);
/* Apply one detented encoder change in the UI/control loop; returns 1 if used. */
int orch_ui_adjust_encoder(orch_ui_state_t *ui, orch_conductor_t *conductor,
                           uint8_t encoder, int8_t delta);
#endif
