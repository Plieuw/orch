/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include "orch_ui.h"

static unsigned draw_calls;
static void test_rect(void *c,int16_t x,int16_t y,uint16_t w,uint16_t h,uint16_t color)
{
    (void)c; (void)x; (void)y; (void)w; (void)h; (void)color; draw_calls++;
}
static void test_line(void *c,int16_t x0,int16_t y0,int16_t x1,int16_t y1,uint16_t color)
{
    (void)c; (void)x0; (void)y0; (void)x1; (void)y1; (void)color; draw_calls++;
}
static void test_text(void *c,int16_t x,int16_t y,const char *v,uint16_t color)
{
    (void)c; (void)x; (void)y; (void)v; (void)color; draw_calls++;
}

int main(void)
{
    orch_ui_state_t ui;
    orch_ui_snapshot_t snapshot;
    orch_conductor_t conductor;
    const orch_ui_page_info_t *page_info;
    orch_ui_display_t display={0,test_rect,test_line,test_text};

    orch_ui_init(&ui);
    page_info=orch_ui_get_page_info(ORCH_UI_HOME,ORCH_UI_TONNETZ_SEQUENCE);
    assert(page_info!=0 && page_info->title[0]=='O');
    assert(page_info->encoder[0][0]=='P');
    page_info=orch_ui_get_page_info(ORCH_UI_TONNETZ,ORCH_UI_TONNETZ_ARP);
    assert(page_info!=0 && page_info->encoder[0][0]=='P');
    page_info=orch_ui_get_page_info(ORCH_UI_SPACE,ORCH_UI_TONNETZ_SEQUENCE);
    assert(page_info!=0 && page_info->encoder[3][0]=='R');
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
    assert(snapshot.selected_adsr.attack_ms==conductor.engine.part_adsr[0].attack_ms);
    assert(snapshot.tonnetz_root==conductor.tonnetz_config.root_pc);
    assert(snapshot.selected_midi_channel==orch_conductor_get_part_midi_channel(&conductor,0u));
    assert(snapshot.selected_articulation==conductor.engine.part_articulation[0]);
    orch_ui_render(&snapshot,&display);
    assert(draw_calls>10u);
    orch_ui_set_page(&ui,ORCH_UI_ENVELOPE);
    { uint16_t old_attack=conductor.engine.part_adsr[0].attack_ms;
      assert(orch_ui_adjust_encoder(&ui,&conductor,0u,1));
      assert(conductor.engine.part_adsr[0].attack_ms>=old_attack); }
    orch_ui_set_page(&ui,ORCH_UI_PERFORMANCE);
    { uint8_t old_expression=conductor.players[0].expression;
      assert(orch_ui_adjust_encoder(&ui,&conductor,0u,1));
      assert(conductor.players[0].expression>=old_expression); }
    orch_ui_set_page(&ui,ORCH_UI_TONNETZ);
    orch_ui_set_tonnetz_focus(&ui,ORCH_UI_TONNETZ_SEQUENCE);
    { uint8_t old_root=conductor.tonnetz_config.root_pc;
      assert(orch_ui_adjust_encoder(&ui,&conductor,0u,1));
      assert(conductor.tonnetz_config.root_pc==(uint8_t)((old_root+1u)%12u)); }
    orch_ui_set_tonnetz_focus(&ui,ORCH_UI_TONNETZ_ARP);
    { uint8_t old_mode=conductor.arp_config.mode;
      assert(orch_ui_adjust_encoder(&ui,&conductor,0u,1));
      assert(conductor.arp_config.mode!=(uint8_t)old_mode || ORCH_ARP_PATTERN_MODE_COUNT==1u); }
    orch_ui_set_page(&ui,ORCH_UI_SPACE);
    assert(!orch_ui_adjust_encoder(&ui,&conductor,0u,1));
    orch_ui_set_page(&ui,ORCH_UI_HOME);
    assert(orch_ui_adjust_encoder(&ui,&conductor,3u,1));
    assert(ui.page==ORCH_UI_PART);

    orch_ui_set_page(&ui,ORCH_UI_HOME);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    orch_ui_set_page(&ui,ORCH_UI_PART);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    orch_ui_set_page(&ui,ORCH_UI_ENVELOPE);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    orch_ui_set_page(&ui,ORCH_UI_TONNETZ);
    orch_ui_set_tonnetz_focus(&ui,ORCH_UI_TONNETZ_SEQUENCE);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    orch_ui_set_tonnetz_focus(&ui,ORCH_UI_TONNETZ_ARP);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    orch_ui_set_page(&ui,ORCH_UI_SPACE);
    orch_ui_read(&ui,&conductor,&snapshot);
    orch_ui_render(&snapshot,&display);
    assert(draw_calls>50u);
    return 0;
}
