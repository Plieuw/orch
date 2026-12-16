/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include "orch_ui.h"

int main(void)
{
    orch_ui_state_t ui;
    orch_ui_snapshot_t snapshot;
    orch_conductor_t conductor;
    const orch_ui_page_info_t *page_info;
    orch_ui_init(&ui);
    page_info=orch_ui_get_page_info(ORCH_UI_HOME,ORCH_UI_TONNETZ_SEQUENCE);
    assert(page_info!=0);
    assert(page_info->title[0]=='O');
    assert(page_info->encoder[0][0]=='S');
    page_info=orch_ui_get_page_info(ORCH_UI_TONNETZ,ORCH_UI_TONNETZ_ARP);
    assert(page_info!=0);
    assert(page_info->encoder[0][0]=='P');
    page_info=orch_ui_get_page_info(ORCH_UI_SPACE,ORCH_UI_TONNETZ_SEQUENCE);
    assert(page_info!=0);
    assert(page_info->encoder[3][0]=='W');
    assert(orch_ui_get_page_info(ORCH_UI_PAGE_COUNT,ORCH_UI_TONNETZ_SEQUENCE)==0);
    assert(ui.page==ORCH_UI_HOME);
    assert(ui.tonnetz_focus==ORCH_UI_TONNETZ_SEQUENCE);
    orch_ui_step_page(&ui,-1);
    assert(ui.page==ORCH_UI_SPACE);
    orch_ui_step_page(&ui,1);
    assert(ui.page==ORCH_UI_HOME);
    orch_ui_select_player(&ui,-1);
    assert(ui.selected_player==ORCH_MAX_PARTS-1u);
    orch_ui_select_player(&ui,1);
    assert(ui.selected_player==0u);
    orch_ui_select_tonnetz_step(&ui,7u,4u);
    assert(ui.selected_tonnetz_step==3u);
    orch_ui_select_tonnetz_step(&ui,4u,0u);
    assert(ui.selected_tonnetz_step==0u);
    orch_ui_set_tonnetz_focus(&ui,ORCH_UI_TONNETZ_ARP);
    assert(ui.tonnetz_focus==ORCH_UI_TONNETZ_ARP);
    orch_conductor_init(&conductor);
    orch_ui_set_page(&ui,ORCH_UI_PERFORMANCE);
    orch_ui_read(&ui,&conductor,&snapshot);
    assert(snapshot.state.page==ORCH_UI_PERFORMANCE);
    assert(snapshot.conductor.phrase_enabled==conductor.phrase_enabled);
    assert(snapshot.conductor.players[0].enabled==conductor.players[0].enabled);
    return 0;
}
