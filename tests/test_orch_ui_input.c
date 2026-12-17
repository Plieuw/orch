/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui_input.h"
#include <assert.h>
#include <stdio.h>

static int send(orch_ui_t *ui, orch_ui_control_t control)
{
    orch_ui_control_event_t event = {control, 0u, 0};
    return orch_ui_handle_control(ui, &event);
}

int main(void)
{
    orch_ui_t ui = {0};
    orch_tonnetz_config_t tonnetz;
    orch_percussion_config_t percussion;
    uint8_t sequence_running = 0u, arp_running = 0u;

    orch_tonnetz_config_init(&tonnetz);
    orch_percussion_config_init(&percussion, ORCH_PERCUSSION_TIMPANI, 9u);
    ui.tonnetz = &tonnetz;
    ui.percussion = &percussion;
    ui.sequence_running = &sequence_running;
    ui.arp_running = &arp_running;

    ui.page = ORCH_UI_HOME;
    assert(send(&ui, ORCH_UI_CONTROL_PAGE_PREVIOUS));
    assert(ui.page == ORCH_UI_PERCUSSION);
    assert(send(&ui, ORCH_UI_CONTROL_PAGE_NEXT));
    assert(ui.page == ORCH_UI_HOME);

    ui.selected_part = 0u;
    assert(send(&ui, ORCH_UI_CONTROL_PART_PREVIOUS));
    assert(ui.selected_part == ORCH_MAX_PARTS - 1u);
    assert(send(&ui, ORCH_UI_CONTROL_PART_NEXT));
    assert(ui.selected_part == 0u);

    assert(!send(&ui, ORCH_UI_CONTROL_LANE_NEXT));
    ui.page = ORCH_UI_SEQUENCE;
    ui.selected_lane = 0u;
    assert(send(&ui, ORCH_UI_CONTROL_LANE_PREVIOUS));
    assert(ui.selected_lane == ORCH_TONNETZ_LANES - 1u);
    assert(send(&ui, ORCH_UI_CONTROL_LANE_NEXT));
    assert(ui.selected_lane == 0u);
    ui.selected_part=6u;
    assert(send(&ui, ORCH_UI_CONTROL_LANE_ASSIGN_SELECTED_PART));
    assert(tonnetz.lane_part[0]==6u);
    assert(send(&ui, ORCH_UI_CONTROL_LANE_ASSIGN_SELECTED_PART)); /* idempotent reassignment */
    ui.selected_step=0u;
    assert(send(&ui, ORCH_UI_CONTROL_STEP_TOGGLE_SELECTED_LANE));
    assert((tonnetz.steps[0].lane_mask&0x01u)==0u);
    assert(send(&ui, ORCH_UI_CONTROL_STEP_TOGGLE_SELECTED_LANE));
    assert((tonnetz.steps[0].lane_mask&0x01u)!=0u);

    assert(send(&ui, ORCH_UI_CONTROL_SEQUENCE_TOGGLE));
    assert(sequence_running == 1u && arp_running == 0u);
    assert(send(&ui, ORCH_UI_CONTROL_ARP_TOGGLE));
    assert(sequence_running == 1u && arp_running == 1u);

    ui.page = ORCH_UI_SEQUENCE;
    ui.selected_step = 0u;
    assert(send(&ui, ORCH_UI_CONTROL_SEQUENCE_STEP_PREVIOUS));
    assert(ui.selected_step == tonnetz.step_count - 1u);
    assert(send(&ui, ORCH_UI_CONTROL_SEQUENCE_STEP_NEXT));
    assert(ui.selected_step == 0u);

    assert(!send(&ui, ORCH_UI_CONTROL_PERCUSSION_STEP_NEXT));
    ui.page = ORCH_UI_PERCUSSION;
    ui.selected_percussion_step = 15u;
    assert(send(&ui, ORCH_UI_CONTROL_PERCUSSION_STEP_NEXT));
    assert(ui.selected_percussion_step == 0u);
    {
        uint8_t before = percussion.hits[0][0].pitch;
        assert(send(&ui, ORCH_UI_CONTROL_PERCUSSION_SLOT_1));
        assert((before == 0u && percussion.hits[0][0].pitch != 0u) ||
               (before != 0u && percussion.hits[0][0].pitch == 0u));
        assert(send(&ui, ORCH_UI_CONTROL_PERCUSSION_SLOT_1));
        assert(percussion.hits[0][0].pitch == before);
    }

    assert(!send(&ui, (orch_ui_control_t)255));
    assert(!orch_ui_handle_control(NULL, NULL));
    puts("ORCH UI semantic input tests passed");
    return 0;
}
