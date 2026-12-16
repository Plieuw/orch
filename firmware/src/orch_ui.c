/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui.h"
#include <stdio.h>
#include <string.h>

static const orch_ui_page_info_t s_page_info[ORCH_UI_PAGE_COUNT] = {
    {"ORCH HOME", {"PLAYER", "PRESET", "MUTE", "PAGE"}, "CONDUCTOR / ORCHESTRA"},
    {"PART", {"PLAYER", "PRESET", "DIVISI", "ENABLE"}, "SECTION / PLAYERS"},
    {"ENVELOPE", {"ATK", "DEC", "SUS", "REL"}, "INSTRUMENT RESPONSE"},
    {"PERFORMANCE", {"EXPR", "CC2", "PHRASE", "MEMORY"}, "CONDUCTOR INTERPRETATION"},
    {"TONNETZ", {"ROOT", "MOVE", "STEP", "GATE"}, "HARMONIC SCORE / SEQUENCE"},
    {"SPACE", {"ROOM —", "DECAY —", "DAMP —", "WET —"}, "ONE SHARED CONCERT HALL"}
};
static const orch_ui_page_info_t s_arp_info = {
    "TONNETZ / ARP", {"PATTERN", "OCT", "RATE", "GATE"},
    "ARP TRAVERSAL / SUBDIVISION"
};

static const char *family_name(uint8_t family)
{
    static const char *const names[ORCH_FAMILY_COUNT] = {
        "STR", "WND", "BRASS", "CONT", "PERC"
    };
    return family < ORCH_FAMILY_COUNT ? names[family] : "----";
}

static const char *phrase_name(uint8_t role)
{
    static const char *const names[] = {
        "OPEN", "CONTINUE", "RESPONSE", "CLIMAX", "CLOSE"
    };
    return role < sizeof(names)/sizeof(names[0]) ? names[role] : "----";
}

static const char *transition_name(uint8_t transition)
{
    static const char *const names[] = {
        "REST", "RELEASE", "CARRY", "TURN", "ANSWER"
    };
    return transition < sizeof(names)/sizeof(names[0]) ? names[transition] : "----";
}

static const char *articulation_name(uint8_t articulation)
{
    static const char *const names[ORCH_ARTICULATION_COUNT] = {
        "NORMAL","LEGATO","DETACHE","MARCATO","TREMOLO","PIZZ"
    };
    return articulation<ORCH_ARTICULATION_COUNT?names[articulation]:"----";
}

static const char *transform_name(uint8_t transform)\n{\n    static const char *const names[4]={"HOLD","P","L","R"};\n    return transform<4u?names[transform]:"?";\n}\n\nstatic const char *pitch_name(uint8_t pitch)
{
    static const char *const names[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    return names[pitch % 12u];
}

static void text_at(const orch_ui_display_t *d, int16_t x, int16_t y,
                    const char *s, uint16_t color)
{
    if (d->text && s) d->text(d->context, x, y, s, color);
}
static void line(const orch_ui_display_t *d, int16_t x0, int16_t y0,
                 int16_t x1, int16_t y1, uint16_t color)
{
    if (d->line) d->line(d->context, x0, y0, x1, y1, color);
}
static void rect(const orch_ui_display_t *d, int16_t x, int16_t y,
                 uint16_t w, uint16_t h, uint16_t color)
{
    if (d->fill_rect) d->fill_rect(d->context, x, y, w, h, color);
}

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
    if(!ui || page>=ORCH_UI_PAGE_COUNT) return;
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
    ui->selected_tonnetz_step=step_count?(uint8_t)(step%step_count):0u;
}
void orch_ui_set_tonnetz_focus(orch_ui_state_t *ui,
                               orch_ui_tonnetz_focus_t focus)
{
    if(!ui || focus>ORCH_UI_TONNETZ_ARP) return;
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
    snapshot->selected_adsr=conductor->engine.part_adsr[snapshot->state.selected_player];
    snapshot->tonnetz_root=conductor->tonnetz_config.root_pc;
    snapshot->tonnetz_minor=conductor->tonnetz_config.minor;
    snapshot->tonnetz_step_count=conductor->tonnetz_config.step_count;
    snapshot->selected_step=(orch_tonnetz_step_t){0u,0u,0u,0u};
    if(snapshot->tonnetz_step_count && snapshot->tonnetz_step_count<=ORCH_TONNETZ_MAX_STEPS) {
        uint8_t step=(uint8_t)(snapshot->state.selected_tonnetz_step%snapshot->tonnetz_step_count);
        snapshot->selected_step=conductor->tonnetz_config.steps[step];
        snapshot->state.selected_tonnetz_step=step;
    }
    snapshot->arp_mode=conductor->arp_config.mode;
    snapshot->arp_gate=conductor->arp_config.gate;
    snapshot->arp_octave_span=conductor->arp_config.octave_span;
    snapshot->arp_step_ticks=conductor->arp_config.step_ticks;
    snapshot->selected_excitation=conductor->engine.part_breath[snapshot->state.selected_player];
    snapshot->selected_articulation=conductor->engine.part_articulation[snapshot->state.selected_player];
    snapshot->selected_midi_channel=orch_conductor_get_part_midi_channel(conductor,snapshot->state.selected_player);
    snapshot->selected_pan=conductor->engine.part_pan[snapshot->state.selected_player];
}

static void draw_header(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    const orch_ui_page_info_t *p=orch_ui_get_page_info(
        (orch_ui_page_t)s->state.page,
        (orch_ui_tonnetz_focus_t)s->state.tonnetz_focus);
    rect(d,0,0,ORCH_UI_WIDTH,ORCH_UI_HEIGHT,ORCH_UI_COLOR_BG);
    text_at(d,4,3,"ORCH",ORCH_UI_COLOR_GOLD);
    text_at(d,53,3,p?p->title:"ORCHESTRA",ORCH_UI_COLOR_IVORY);
    { char page[8]; snprintf(page,sizeof(page),"%02u/06",(unsigned)s->state.page+1u); text_at(d,207,3,page,ORCH_UI_COLOR_MUTED); }
    line(d,3,14,237,14,ORCH_UI_COLOR_GOLD);
    line(d,3,15,237,15,ORCH_UI_COLOR_PANEL);
}

static void draw_encoders(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    const orch_ui_page_info_t *p=orch_ui_get_page_info(
        (orch_ui_page_t)s->state.page,
        (orch_ui_tonnetz_focus_t)s->state.tonnetz_focus);
    uint8_t i;
    line(d,3,104,237,104,ORCH_UI_COLOR_GOLD);
    for(i=0;i<4u;i++) {
        int16_t x=(int16_t)(5u+i*59u);
        text_at(d,x,108,p?p->encoder[i]:"",ORCH_UI_COLOR_GOLD);
        if(i) line(d,(int16_t)(x-3),106,(int16_t)(x-3),122,ORCH_UI_COLOR_PANEL);
    }
}

static void draw_home(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    uint8_t row;
    char b[32];
    static const uint16_t colors[ORCH_FAMILY_COUNT] = {
        ORCH_UI_COLOR_RED,ORCH_UI_COLOR_TEAL,ORCH_UI_COLOR_AMBER,
        ORCH_UI_COLOR_GOLD,ORCH_UI_COLOR_IVORY
    };
    /* Small proscenium above a readable four-player roster. */
    line(d,8,29,232,29,ORCH_UI_COLOR_MUTED);
    line(d,8,29,8,80,ORCH_UI_COLOR_PANEL);
    line(d,232,29,232,80,ORCH_UI_COLOR_PANEL);
    for(row=0;row<4u;row++) {
        uint8_t index=(uint8_t)((s->state.selected_player+row)%ORCH_MAX_PARTS);
        const orch_player_snapshot_t *p=&s->conductor.players[index];
        int16_t y=(int16_t)(34u+row*12u);
        uint8_t voices=p->active_voices;
        rect(d,12,y+1,4,6,p->family<ORCH_FAMILY_COUNT?colors[p->family]:ORCH_UI_COLOR_MUTED);
        snprintf(b,sizeof(b),"%c%u %-4s",index==s->state.selected_player?'>':' ',
                 index+1u,family_name(p->family));
        text_at(d,21,y,b,p->enabled?ORCH_UI_COLOR_IVORY:ORCH_UI_COLOR_MUTED);
        rect(d,100,y+2,58,4,ORCH_UI_COLOR_PANEL);
        if(voices) rect(d,100,y+2,(uint16_t)voices*58u/ORCH_MAX_VOICES,4,colors[p->family]);
        snprintf(b,sizeof(b),"%uV %s",voices,p->enabled?"ON":"OFF");
        text_at(d,166,y,b,p->enabled?ORCH_UI_COLOR_GOLD:ORCH_UI_COLOR_MUTED);
    }
    snprintf(b,sizeof(b),"VOICES %u/%u",s->conductor.active_voices,ORCH_MAX_VOICES);
    text_at(d,8,84,b,ORCH_UI_COLOR_GOLD);
    snprintf(b,sizeof(b),"STEALS %lu",(unsigned long)s->conductor.voice_steals);
    text_at(d,128,84,b,ORCH_UI_COLOR_MUTED);
}

static void draw_part(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    const orch_player_snapshot_t *p=&s->conductor.players[s->state.selected_player];
    const orch_instrument_preset_t *preset=orch_preset_get((orch_preset_id_t)p->preset);
    char b[32];
    uint8_t lo=preset?preset->range_low:0u,hi=preset?preset->range_high:127u;
    uint8_t xlo=(uint8_t)(8u+(uint16_t)lo*224u/128u);
    uint8_t xhi=(uint8_t)(8u+(uint16_t)(hi+1u)*224u/128u);
    text_at(d,8,23,"PLAYER / INSTRUMENT",ORCH_UI_COLOR_MUTED);
    snprintf(b,sizeof(b),"P%u  %s",s->state.selected_player+1u,
             preset?preset->name:family_name(p->family));
    text_at(d,8,35,b,ORCH_UI_COLOR_IVORY);
    text_at(d,8,49,"REGISTER",ORCH_UI_COLOR_GOLD);
    rect(d,8,58,224,9,ORCH_UI_COLOR_PANEL);
    rect(d,xlo,58,(uint16_t)(xhi-xlo),9,ORCH_UI_COLOR_GOLD);
    line(d,8,71,232,71,ORCH_UI_COLOR_MUTED);
    { static const uint8_t notes[4]={24u,48u,72u,96u};
      static const char *const names[4]={"C1","C3","C5","C7"};
      uint8_t k;
      for(k=0;k<4u;k++) {
          int16_t x=(int16_t)(8u+(uint16_t)notes[k]*224u/128u);
          line(d,x,69,x,73,ORCH_UI_COLOR_GOLD);
          text_at(d,(int16_t)(x-5),74,names[k],ORCH_UI_COLOR_MUTED);
      }
    }
    snprintf(b,sizeof(b),"CH %u  NOTES %u",s->selected_midi_channel+1u,p->active_notes);
    text_at(d,8,85,b,ORCH_UI_COLOR_IVORY);
    snprintf(b,sizeof(b),"%s  DIVISI %s",p->enabled?"ENABLED":"MUTED",
             p->divisi_enabled?"ON":"OFF");
    text_at(d,8,96,b,ORCH_UI_COLOR_MUTED);
}
static void draw_envelope(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    const orch_adsr_t *a=&s->selected_adsr;
    uint32_t total=(uint32_t)a->attack_ms+a->decay_ms+a->release_ms;
    uint32_t scale=total>4000u?total:4000u;
    int16_t x1=(int16_t)(8u+(uint32_t)a->attack_ms*218u/scale);
    int16_t x2=(int16_t)(x1+(uint32_t)a->decay_ms*218u/scale);
    int16_t x3=(int16_t)(8u+(uint32_t)(a->attack_ms+a->decay_ms)*218u/scale);
    int16_t sustain_y=(int16_t)(88u-(uint16_t)a->sustain*58u/127u);
    char b[32];
    line(d,8,89,8,27,ORCH_UI_COLOR_MUTED);
    line(d,8,89,231,89,ORCH_UI_COLOR_MUTED);
    line(d,8,89,x1,30,ORCH_UI_COLOR_GOLD);
    line(d,x1,30,x2,sustain_y,ORCH_UI_COLOR_GOLD);
    line(d,x2,sustain_y,x3,sustain_y,ORCH_UI_COLOR_GOLD);
    line(d,x3,sustain_y,231,89,ORCH_UI_COLOR_GOLD);
    snprintf(b,sizeof(b),"A %ums D %ums",a->attack_ms,a->decay_ms);
    text_at(d,8,96,b,ORCH_UI_COLOR_IVORY);
    snprintf(b,sizeof(b),"S %u R %ums",a->sustain,a->release_ms);
    text_at(d,125,96,b,ORCH_UI_COLOR_GOLD);
}
static void draw_tonnetz(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    char b[32];
    uint8_t i;
    const orch_tonnetz_step_t *step=&s->selected_step;
    for(i=0;i<4u;i++) {
        int16_t y=(int16_t)(32u+i*14u);
        int16_t mid=(int16_t)(58u+(i%2u)*18u);
        line(d,35,y,120,mid,ORCH_UI_COLOR_PANEL);
        line(d,120,mid,204,(int16_t)(58u+((i+1u)%2u)*18u),ORCH_UI_COLOR_PANEL);
        rect(d,32,y-2,5,5,i==0?ORCH_UI_COLOR_RED:(i==1?ORCH_UI_COLOR_AMBER:(i==2?ORCH_UI_COLOR_TEAL:ORCH_UI_COLOR_GOLD)));
        rect(d,118,mid-2,5,5,ORCH_UI_COLOR_GOLD);
        snprintf(b,sizeof(b),"%c", "SATB"[i]); text_at(d,8,y-3,b,ORCH_UI_COLOR_IVORY);
    }
    snprintf(b,sizeof(b),"KEY %s %s",pitch_name(s->tonnetz_root),
             s->tonnetz_minor?"MIN":"MAJ");
    text_at(d,8,83,b,ORCH_UI_COLOR_IVORY);
    if(s->state.tonnetz_focus==ORCH_UI_TONNETZ_ARP) {
        const char *mode=orch_arp_pattern_mode_name((orch_arp_pattern_mode_t)s->arp_mode);
        snprintf(b,sizeof(b),"ARP %s",mode?mode:"--");
        text_at(d,105,83,b,ORCH_UI_COLOR_GOLD);
        snprintf(b,sizeof(b),"GATE %u OCT %u RATE %u",s->arp_gate,s->arp_octave_span,s->arp_step_ticks);
    } else {
        snprintf(b,sizeof(b),"STEP %u/%u",s->state.selected_tonnetz_step+1u,s->tonnetz_step_count);
        text_at(d,105,83,b,ORCH_UI_COLOR_GOLD);
        snprintf(b,sizeof(b),"%s VEL %u GATE %u",transform_name(step->transform),step->velocity,step->gate);
    }
    text_at(d,8,96,b,ORCH_UI_COLOR_MUTED);
}


static void draw_performance(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    const orch_player_snapshot_t *p=&s->conductor.players[s->state.selected_player];
    char b[32];
    uint8_t expression=p->expression;
    uint8_t velocity=s->selected_excitation;
    text_at(d,8,23,"EXPRESSION",ORCH_UI_COLOR_IVORY);
    rect(d,90,25,140,7,ORCH_UI_COLOR_PANEL);
    rect(d,90,25,(uint16_t)expression*140u/127u,7,ORCH_UI_COLOR_GOLD);
    snprintf(b,sizeof(b),"%u",expression); text_at(d,205,36,b,ORCH_UI_COLOR_GOLD);
    text_at(d,8,47,"CC2 EXCITATION",ORCH_UI_COLOR_IVORY);
    rect(d,90,49,140,7,ORCH_UI_COLOR_PANEL);
    rect(d,90,49,(uint16_t)velocity*140u/127u,7,ORCH_UI_COLOR_TEAL);
    snprintf(b,sizeof(b),"%u",velocity); text_at(d,205,60,b,ORCH_UI_COLOR_GOLD);
    snprintf(b,sizeof(b),"PHRASE %s",phrase_name(s->conductor.phrase_role));
    text_at(d,8,75,b,ORCH_UI_COLOR_IVORY);
    snprintf(b,sizeof(b),"MEM %u %s  %s",s->conductor.phrase_memory_tension,
             transition_name(s->conductor.phrase_transition),
             articulation_name(s->selected_articulation));
    text_at(d,8,90,b,ORCH_UI_COLOR_MUTED);
}

static void draw_space(const orch_ui_snapshot_t *s,const orch_ui_display_t *d)
{
    (void)s;
    text_at(d,8,24,"SHARED CONCERT HALL",ORCH_UI_COLOR_GOLD);
    line(d,12,86,120,33,ORCH_UI_COLOR_MUTED);
    line(d,120,33,228,86,ORCH_UI_COLOR_MUTED);
    line(d,35,86,120,48,ORCH_UI_COLOR_PANEL);
    line(d,205,86,120,48,ORCH_UI_COLOR_PANEL);
    text_at(d,8,94,"REVERB CONTROLS NOT YET IN ENGINE",ORCH_UI_COLOR_MUTED);
}


static uint8_t ui_step_u8(uint8_t value,int8_t delta,uint8_t minimum,uint8_t maximum)
{
    int16_t next=(int16_t)value+delta;
    if(next<minimum) next=minimum;
    if(next>maximum) next=maximum;
    return (uint8_t)next;
}

int orch_ui_adjust_encoder(orch_ui_state_t *ui, orch_conductor_t *c,
                           uint8_t encoder, int8_t delta)
{
    uint8_t part;
    if(!ui || !c || encoder>3u || !delta || ui->page>=ORCH_UI_PAGE_COUNT)
        return 0;
    part=ui->selected_player;
    if(part>=ORCH_MAX_PARTS) return 0;

    switch(ui->page) {
    case ORCH_UI_HOME:
        if(encoder==0u) { orch_ui_select_player(ui,delta); return 1; }
        if(encoder==1u) {
            uint8_t id=(uint8_t)c->part_preset[part];
            int16_t next=(int16_t)id+delta;
            while(next<0) next=(int16_t)(ORCH_PRESET_COUNT-1u);
            while(next>=(int16_t)ORCH_PRESET_COUNT) next=0;
            return orch_conductor_set_part_preset(c,part,(orch_preset_id_t)next);
        }
        if(encoder==2u) {
            orch_conductor_set_player_enabled(c,part,(uint8_t)!c->players[part].enabled);
            return 1;
        }
        orch_ui_step_page(ui,delta);
        return 1;
    case ORCH_UI_PART:
        if(encoder==0u) { orch_ui_select_player(ui,delta); return 1; }
        if(encoder==1u) {
            uint8_t id=(uint8_t)c->part_preset[part];
            int16_t next=(int16_t)id+delta;
            while(next<0) next=(int16_t)(ORCH_PRESET_COUNT-1u);
            while(next>=(int16_t)ORCH_PRESET_COUNT) next=0;
            return orch_conductor_set_part_preset(c,part,(orch_preset_id_t)next);
        }
        if(encoder==2u) {
            uint8_t section=c->players[part].section;
            orch_conductor_set_section_divisi(c,section,
                (uint8_t)!c->sections[section].divisi_enabled);
            return 1;
        }
        orch_conductor_set_player_enabled(c,part,(uint8_t)!c->players[part].enabled);
        return 1;
    case ORCH_UI_ENVELOPE: {
        orch_adsr_t *a=&c->engine.part_adsr[part];
        if(encoder==0u) a->attack_ms=(uint16_t)ui_step_u8(
            (uint8_t)(a->attack_ms/10u),delta,0u,100u)*10u;
        else if(encoder==1u) a->decay_ms=(uint16_t)ui_step_u8(
            (uint8_t)(a->decay_ms/10u),delta,0u,100u)*10u;
        else if(encoder==2u) a->sustain=ui_step_u8(a->sustain,delta,0u,127u);
        else a->release_ms=(uint16_t)ui_step_u8(
            (uint8_t)(a->release_ms/10u),delta,0u,100u)*10u;
        return 1;
    }
    case ORCH_UI_PERFORMANCE:
        if(encoder==0u) {
            uint8_t v=ui_step_u8(c->players[part].expression,delta,0u,127u);
            orch_conductor_set_player_expression(c,part,v);
            return 1;
        }
        if(encoder==1u) {
            uint8_t v=ui_step_u8(c->engine.part_breath[part],delta,0u,127u);
            orch_conductor_control_change(c,part,2u,v);
            return 1;
        }
        if(encoder==2u) {
            orch_conductor_set_phrasing(c,(uint8_t)!c->phrase_enabled,
                                        c->phrase_length_steps);
            return 1;
        }
        return 0;
    case ORCH_UI_TONNETZ:
        if(ui->tonnetz_focus==ORCH_UI_TONNETZ_SEQUENCE) {
            orch_tonnetz_config_t config=c->tonnetz_config;
            uint8_t step;
            if(encoder==0u) {
                int16_t root=(int16_t)config.root_pc+delta;
                root=(int16_t)(root%12);
                if(root<0) root=(int16_t)(root+12);
                config.root_pc=(uint8_t)root;
            } else if(encoder==1u) {
                if(!config.step_count || config.step_count>ORCH_TONNETZ_MAX_STEPS) return 0;
                step=(uint8_t)(ui->selected_tonnetz_step%config.step_count);
                int16_t transform=(int16_t)config.steps[step].transform+delta;
                transform=(int16_t)(transform%4);
                if(transform<0) transform=(int16_t)(transform+4);
                config.steps[step].transform=(uint8_t)transform;
            } else if(encoder==2u) {
                if(!config.step_count) return 0;
                int16_t selected=(int16_t)ui->selected_tonnetz_step+delta;
                selected=(int16_t)(selected%config.step_count);
                if(selected<0) selected=(int16_t)(selected+config.step_count);
                orch_ui_select_tonnetz_step(ui,(uint8_t)selected,config.step_count);
                return 1;
            } else {
                if(!config.step_count || config.step_count>ORCH_TONNETZ_MAX_STEPS) return 0;
                step=(uint8_t)(ui->selected_tonnetz_step%config.step_count);
                config.steps[step].gate=ui_step_u8(config.steps[step].gate,delta,0u,127u);
            }
            orch_conductor_set_tonnetz(c,&config);
            return 1;
        } else {
            orch_arp_pattern_config_t config=c->arp_config;
            if(encoder==0u) {
                int16_t mode=(int16_t)config.mode+delta;
                mode=(int16_t)(mode%ORCH_ARP_PATTERN_MODE_COUNT);
                if(mode<0) mode=(int16_t)(mode+ORCH_ARP_PATTERN_MODE_COUNT);
                config.mode=(uint8_t)mode;
            }
            else if(encoder==1u) config.octave_span=ui_step_u8(config.octave_span,delta,1u,4u);
            else if(encoder==2u) {
                int32_t frames=(int32_t)config.step_frames+(int32_t)delta*128;
                int32_t ticks=(int32_t)config.step_ticks+(int32_t)delta*12;
                if(frames<64) frames=64;
                if(frames>65535) frames=65535;
                if(ticks<1) ticks=1;
                if(ticks>65535) ticks=65535;
                config.step_frames=(uint16_t)frames;
                config.step_ticks=(uint16_t)ticks;
            } else config.gate=ui_step_u8(config.gate,delta,1u,127u);
            orch_conductor_set_arp(c,c->arp_enabled,&config);
            return 1;
        }
    case ORCH_UI_SPACE:
    default:
        /* Shared reverb parameters are not exposed until the reverb DSP is integrated. */
        return 0;
    }
}

void orch_ui_render(const orch_ui_snapshot_t *snapshot,
                    const orch_ui_display_t *display)
{
    if(!snapshot || !display) return;
    draw_header(snapshot,display);
    switch(snapshot->state.page) {
    case ORCH_UI_HOME: draw_home(snapshot,display); break;
    case ORCH_UI_PART: draw_part(snapshot,display); break;
    case ORCH_UI_ENVELOPE: draw_envelope(snapshot,display); break;
    case ORCH_UI_PERFORMANCE: draw_performance(snapshot,display); break;
    case ORCH_UI_TONNETZ: draw_tonnetz(snapshot,display); break;
    case ORCH_UI_SPACE: draw_space(snapshot,display); break;
    default: text_at(display,8,40,"INVALID PAGE",ORCH_UI_COLOR_RED); break;
    }
    draw_encoders(snapshot,display);
}
