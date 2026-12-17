/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui_input.h"

static uint8_t adjacent_part(uint8_t part, int8_t direction)
{
    int16_t next = (int16_t)part + direction;
    if (next < 0) next = (int16_t)(ORCH_MAX_PARTS - 1u);
    if (next >= (int16_t)ORCH_MAX_PARTS) next = 0;
    return (uint8_t)next;
}

static orch_ui_page_t adjacent_page(orch_ui_page_t page, int8_t direction)
{
    int16_t next = (int16_t)page + direction;
    if (next < 0) next = (int16_t)(ORCH_UI_PAGE_COUNT - 1u);
    if (next >= (int16_t)ORCH_UI_PAGE_COUNT) next = 0;
    return (orch_ui_page_t)next;
}

int orch_ui_handle_control(orch_ui_t *ui,
                           const orch_ui_control_event_t *event)
{
    if (!ui || !event) return 0;

    switch (event->control) {
    case ORCH_UI_CONTROL_PAGE_PREVIOUS:
        return orch_ui_set_page(ui, adjacent_page(ui->page, -1));
    case ORCH_UI_CONTROL_PAGE_NEXT:
        return orch_ui_set_page(ui, adjacent_page(ui->page, 1));
    case ORCH_UI_CONTROL_PART_PREVIOUS:
        ui->selected_part = adjacent_part(ui->selected_part, -1);
        return 1;
    case ORCH_UI_CONTROL_PART_NEXT:
        ui->selected_part = adjacent_part(ui->selected_part, 1);
        return 1;
    case ORCH_UI_CONTROL_LANE_PREVIOUS:
    case ORCH_UI_CONTROL_LANE_NEXT:
        if (ui->page != ORCH_UI_SEQUENCE) return 0;
        if (event->control == ORCH_UI_CONTROL_LANE_PREVIOUS)
            ui->selected_lane = (uint8_t)((ui->selected_lane + ORCH_TONNETZ_LANES - 1u) % ORCH_TONNETZ_LANES);
        else
            ui->selected_lane = (uint8_t)((ui->selected_lane + 1u) % ORCH_TONNETZ_LANES);
        return 1;
    case ORCH_UI_CONTROL_STEP_TOGGLE_SELECTED_LANE:
        return orch_ui_toggle_step_lane(ui);
    case ORCH_UI_CONTROL_LANE_ASSIGN_SELECTED_PART:
        if (ui->page != ORCH_UI_SEQUENCE || !ui->tonnetz ||
            ui->selected_part >= ORCH_MAX_PARTS) return 0;
        return orch_tonnetz_set_lane_part(ui->tonnetz,
            (uint8_t)(ui->selected_lane % ORCH_TONNETZ_LANES),
            ui->selected_part);
    case ORCH_UI_CONTROL_SEQUENCE_TOGGLE:
        orch_ui_toggle_sequence(ui);
        return 1;
    case ORCH_UI_CONTROL_ARP_TOGGLE:
        orch_ui_toggle_arp(ui);
        return 1;
    case ORCH_UI_CONTROL_SEQUENCE_STEP_PREVIOUS:
    case ORCH_UI_CONTROL_SEQUENCE_STEP_NEXT:
        if (ui->page != ORCH_UI_SEQUENCE || !ui->tonnetz ||
            !ui->tonnetz->step_count) return 0;
        orch_ui_select_step(ui, (uint8_t)(
            ui->selected_step +
            (event->control == ORCH_UI_CONTROL_SEQUENCE_STEP_NEXT ? 1u :
             (uint8_t)(ui->tonnetz->step_count - 1u))));
        return 1;
    case ORCH_UI_CONTROL_PERCUSSION_STEP_PREVIOUS:
    case ORCH_UI_CONTROL_PERCUSSION_STEP_NEXT:
        if (ui->page != ORCH_UI_PERCUSSION || !ui->percussion) return 0;
        orch_ui_select_percussion_step(ui, (uint8_t)(
            ui->selected_percussion_step +
            (event->control == ORCH_UI_CONTROL_PERCUSSION_STEP_NEXT ? 1u :
             (uint8_t)(ORCH_PERCUSSION_STEPS - 1u))));
        return 1;
    case ORCH_UI_CONTROL_PERCUSSION_SLOT_1:
    case ORCH_UI_CONTROL_PERCUSSION_SLOT_2:
    case ORCH_UI_CONTROL_PERCUSSION_SLOT_3:
        if (ui->page != ORCH_UI_PERCUSSION || !ui->percussion) return 0;
        return orch_ui_toggle_percussion_hit(
            ui, (uint8_t)(event->control -
                          ORCH_UI_CONTROL_PERCUSSION_SLOT_1));
    case ORCH_UI_CONTROL_SPACE_FOCUS:
        if (ui->page != ORCH_UI_SPACE || !ui->space) return 0;
        orch_ui_toggle_space_focus(ui);
        return 1;
    case ORCH_UI_CONTROL_ENCODER:
        return orch_ui_adjust_encoder(ui, event->encoder, event->value);
    default:
        return 0;
    }
}
