/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui.h"
#include <string.h>


static const orch_ui_page_info_t s_page_info[ORCH_UI_PAGE_COUNT] = {
    {"ORCH HOME", {"SECTION", "PLAYER", "VOICES", "PRESET"}, "CONDUCTOR / ORCHESTRA"},
    {"PART", {"PLAYER", "REGISTER", "DIVISI", "ENABLE"}, "SECTION / PLAYERS"},
    {"ENVELOPE", {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"}, "INSTRUMENT RESPONSE"},
    {"PERFORMANCE", {"EXPRESSION", "EXCITATION", "PHRASE", "MEMORY"}, "CONDUCTOR INTERPRETATION"},
    {"TONNETZ", {"ROOT", "TRANSFORM", "STEP", "GATE"}, "HARMONIC SCORE / SEQUENCE"},
    {"SPACE", {"WIDTH", "DECAY", "DAMPING", "WET"}, "ONE SHARED CONCERT HALL"}
};

static const orch_ui_page_info_t s_arp_info = {
    "TONNETZ / ARP", {"PATTERN", "DIRECTION", "RATE", "GATE"},
    "ARP TRAVERSAL / SUBDIVISION"
};

const orch_ui_page_info_t *orch_ui_get_page_info(orch_ui_page_t page,
                                                  orch_ui_tonnetz_focus_t focus)
{
    if(page>=ORCH_UI_PAGE_COUNT) return 0;
    if(page==ORCH_UI_TONNETZ && focus==ORCH_UI_TONNETZ_ARP)
        return &s_arp_info;
    return &s_page_info[page];
}

void orch_ui_init(orch_ui_state_t *ui)
{
    if(!ui) return;
    memset(ui,0,sizeof(*ui));
    ui->page=ORCH_UI_HOME;
    ui->tonnetz_focus=ORCH_UI_TONNETZ_SEQUENCE;
}

void orch_ui_set_page(orch_ui_state_t *ui,orch_ui_page_t page)
{
    if(!ui) return;
    if(page>=ORCH_UI_PAGE_COUNT) return;
    ui->page=(uint8_t)page;
}

void orch_ui_step_page(orch_ui_state_t *ui,int8_t direction)
{
    int16_t page;
    if(!ui || !direction) return;
    page=(int16_t)ui->page+(direction>0?1:-1);
    if(page<0) page=(int16_t)(ORCH_UI_PAGE_COUNT-1u);
    if(page>=ORCH_UI_PAGE_COUNT) page=0;
    ui->page=(uint8_t)page;
}

void orch_ui_select_player(orch_ui_state_t *ui,int8_t direction)
{
    int16_t player;
    if(!ui || !direction) return;
    player=(int16_t)ui->selected_player+(direction>0?1:-1);
    if(player<0) player=(int16_t)(ORCH_MAX_PARTS-1u);
    if(player>=(int16_t)ORCH_MAX_PARTS) player=0;
    ui->selected_player=(uint8_t)player;
}

void orch_ui_select_tonnetz_step(orch_ui_state_t *ui,uint8_t step,
                                 uint8_t step_count)
{
    if(!ui) return;
    if(!step_count) { ui->selected_tonnetz_step=0u; return; }
    ui->selected_tonnetz_step=(uint8_t)(step%step_count);
}

void orch_ui_set_tonnetz_focus(orch_ui_state_t *ui,
                               orch_ui_tonnetz_focus_t focus)
{
    if(!ui) return;
    if(focus>ORCH_UI_TONNETZ_ARP) return;
    ui->tonnetz_focus=(uint8_t)focus;
}

void orch_ui_read(const orch_ui_state_t *ui,const orch_conductor_t *conductor,
                  orch_ui_snapshot_t *snapshot)
{
    if(!ui || !conductor || !snapshot) return;
    snapshot->state=*ui;
    orch_conductor_get_status(conductor,&snapshot->conductor);
    if(snapshot->state.selected_player>=ORCH_MAX_PARTS)
        snapshot->state.selected_player=(uint8_t)(ORCH_MAX_PARTS-1u);
}
