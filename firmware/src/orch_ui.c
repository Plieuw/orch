/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui.h"
#include <string.h>

static uint8_t clamp7(int32_t v)
{
    if (v < 0) return 0u;
    if (v > 127) return 127u;
    return (uint8_t)v;
}
static uint8_t wrap(uint8_t v, uint8_t count, int16_t d)
{
    int16_t n=(int16_t)v+d;
    while(n<0) n=(int16_t)(n+count);
    while(n>=count) n=(int16_t)(n-count);
    return (uint8_t)n;
}
static uint8_t selected_section(const orch_ui_t *u)
{
    return u->performance->part_section[u->selected_part];
}
static uint8_t selected_lane(const orch_ui_t *u)
{
    return (uint8_t)(u->selected_part % ORCH_TONNETZ_LANES);
}
void orch_ui_init(orch_ui_t *u, orch_engine_t *e, orch_performance_t *p,
                  orch_tonnetz_config_t *t, orch_tonnetz_state_t *ts, orch_arp_pattern_config_t *a,
                  orch_arp_config_t *o, orch_space_control_t *s,
                  uint8_t *seq, uint8_t *arp)
{
    uint8_t i;
    if(!u) return;
    memset(u,0,sizeof(*u));
    u->engine=e; u->performance=p; u->tonnetz=t; u->tonnetz_state=ts; u->arp_pattern=a;
    u->ornaments=o; u->space=s; u->sequence_running=seq; u->arp_running=arp;
    for(i=0u;i<ORCH_MAX_PARTS;i++) u->preset[i]=(uint8_t)ORCH_PRESET_VIOLIN;
}
int orch_ui_set_page(orch_ui_t *u, orch_ui_page_t page)
{
    if(!u || (unsigned)page>=ORCH_UI_PAGE_COUNT) return 0;
    u->page=page; return 1;
}
void orch_ui_page_button(orch_ui_t *u, orch_ui_page_t page)
{
    (void)orch_ui_set_page(u,page);
}
void orch_ui_select_step(orch_ui_t *u,uint8_t step)
{
    if(!u || !u->tonnetz || !u->tonnetz->step_count) return;
    u->selected_step=(uint8_t)(step%u->tonnetz->step_count);
}
int orch_ui_read(const orch_ui_t *u,orch_ui_snapshot_t *s)
{
    orch_reverb_config_t room;
    orch_adsr_t adsr;
    uint8_t part,step,lane;
    if(!u||!s||!u->engine||!u->performance||!u->tonnetz||
       !u->tonnetz_state||!u->arp_pattern||!u->ornaments||!u->space||!u->space->reverb||!u->tonnetz->step_count) return 0;
    memset(s,0,sizeof(*s));
    part=u->selected_part; lane=selected_lane(u);
    step=(uint8_t)(u->selected_step%u->tonnetz->step_count);
    s->page=u->page; s->selected_part=part; s->selected_lane=lane;
    s->selected_step=step; s->preset=u->preset[part];
    s->active_voices=orch_engine_active_voices(u->engine);
    s->voice_steals=(uint8_t)(orch_engine_get_voice_steals(u->engine)>255u?255u:orch_engine_get_voice_steals(u->engine));
    s->rejected_notes=(uint8_t)(orch_engine_get_rejected_notes(u->engine)>255u?255u:orch_engine_get_rejected_notes(u->engine));
    s->family=orch_engine_get_part_family(u->engine,part);
    s->pan=orch_engine_get_part_pan(u->engine,part);
    s->section=u->performance->part_section[part];
    s->expression=orch_engine_get_part_control(u->engine,part,11u);
    s->excitation=orch_engine_get_part_control(u->engine,part,2u);
    s->sequence_running=u->sequence_running?*u->sequence_running:0u;
    s->arp_running=u->arp_running?*u->arp_running:0u;
    s->root_pc=u->tonnetz_state->root_pc; s->minor=u->tonnetz_state->minor;
    s->step_count=u->tonnetz->step_count;
    s->step_transform=u->tonnetz->steps[step].transform;
    s->step_velocity=u->tonnetz->steps[step].velocity;
    s->step_gate=u->tonnetz->steps[step].gate;
    s->arp_mode=u->arp_pattern->mode; s->arp_gate=u->arp_pattern->gate;
    s->arp_octaves=u->arp_pattern->octave_span;
    s->arp_step_ticks=u->arp_pattern->step_ticks;
    s->ornament_mask=u->ornaments->enabled_mask;
    s->ornament_probability=u->ornaments->probability;
    if(!orch_engine_get_part_adsr(u->engine,part,&adsr)) return 0;
    s->adsr=adsr;
    orch_reverb_get_config(u->space->reverb,&room);
    s->room=room.room; s->decay=room.decay; s->damping=room.damping; s->wet=room.wet;
    s->room_focus=(uint8_t)orch_space_control_get_focus(u->space);
    switch(u->page) {
    case ORCH_UI_HOME: s->available_encoders=0x0fu; break;
    case ORCH_UI_PART: s->available_encoders=0x0fu; break;
    case ORCH_UI_ENVELOPE: s->available_encoders=0x0fu; break;
    case ORCH_UI_PERFORMANCE: s->available_encoders=0x0fu; break;
    case ORCH_UI_SEQUENCE: s->available_encoders=0x0fu; break;
    case ORCH_UI_ARP: s->available_encoders=0x0fu; break;
    case ORCH_UI_SPACE: s->available_encoders=0x0fu; break;
    default: return 0;
    }
    return 1;
}
static int adjust_adsr(orch_ui_t *u,uint8_t enc,int16_t d)
{
    orch_adsr_t a;
    if(!orch_engine_get_part_adsr(u->engine,u->selected_part,&a)) return 0;
    if(enc==0u) a.attack_ms=(uint16_t)((a.attack_ms+d<1)?1:(a.attack_ms+d>2000?2000:a.attack_ms+d));
    else if(enc==1u) a.decay_ms=(uint16_t)((a.decay_ms+d<1)?1:(a.decay_ms+d>4000?4000:a.decay_ms+d));
    else if(enc==2u) a.sustain=clamp7((int32_t)a.sustain+d);
    else if(enc==3u) a.release_ms=(uint16_t)((a.release_ms+d<1)?1:(a.release_ms+d>5000?5000:a.release_ms+d));
    else return 0;
    return orch_engine_set_part_adsr(u->engine,u->selected_part,&a);
}
int orch_ui_adjust_encoder(orch_ui_t *u,uint8_t enc,int16_t d)
{
    uint8_t part,lane,section;
    int16_t v;
    if(!u||enc>=ORCH_UI_ENCODERS||!d||!u->engine||!u->performance||
       !u->tonnetz||!u->tonnetz_state||!u->arp_pattern||!u->ornaments||!u->space) return 0;
    part=u->selected_part; lane=selected_lane(u); section=selected_section(u);
    switch(u->page) {
    case ORCH_UI_HOME:
        if(enc==0u) { u->selected_part=wrap(part,ORCH_MAX_PARTS,d); return 1; }
        if(enc==1u) {
            uint8_t id=wrap(u->preset[part],ORCH_PRESET_COUNT,d);
            if(!orch_preset_apply(u->engine,part,(orch_preset_id_t)id)) return 0;
            (void)orch_preset_apply_tonnetz_range(u->tonnetz,lane,(orch_preset_id_t)id);
            u->preset[part]=id; return 1;
        }
        if(enc==2u) { orch_engine_set_part_pan(u->engine,part,clamp7((int32_t)orch_engine_get_part_pan(u->engine,part)+d)); return 1; }
        if(enc==3u) {
            uint8_t next=wrap(section,ORCH_CONDUCTOR_SECTIONS,d);
            if(!orch_performance_set_part_section(u->performance,part,next)) return 0;
            return orch_engine_set_part_section(u->engine,part,next);
        }
        break;
    case ORCH_UI_PART:
        if(enc==0u) { u->selected_part=wrap(part,ORCH_MAX_PARTS,d); return 1; }
        if(enc==1u) {
            uint8_t next=wrap(section,ORCH_CONDUCTOR_SECTIONS,d);
            if(!orch_performance_set_part_section(u->performance,part,next)) return 0;
            return orch_engine_set_part_section(u->engine,part,next);
        }
        if(enc==2u||enc==3u) {
            uint8_t low=u->tonnetz->lane_low[lane],high=u->tonnetz->lane_high[lane];
            uint8_t center=u->tonnetz->lane_center[lane];
            v=(int16_t)(enc==2u?low:high)+d;
            if(v<0) v=0;
            if(v>127) v=127;
            if(enc==2u) { low=(uint8_t)v; if(low>high) high=low; }
            else { high=(uint8_t)v; if(high<low) low=high; }
            if(center<low) center=low;
            if(center>high) center=high;
            return orch_tonnetz_set_lane_range(u->tonnetz,lane,low,high,center);
        }
        break;
    case ORCH_UI_ENVELOPE: return adjust_adsr(u,enc,d);
    case ORCH_UI_PERFORMANCE:
        if(enc==0u) { orch_engine_control_change(u->engine,part,11u,clamp7((int32_t)orch_engine_get_part_control(u->engine,part,11u)+d)); return 1; }
        if(enc==1u) { orch_engine_control_change(u->engine,part,2u,clamp7((int32_t)orch_engine_get_part_control(u->engine,part,2u)+d)); return 1; }
        if(enc==2u) { u->performance->conductor.phrase_depth=clamp7((int32_t)u->performance->conductor.phrase_depth+d); return 1; }
        if(enc==3u) { u->performance->conductor.base_dynamics=clamp7((int32_t)u->performance->conductor.base_dynamics+d); return 1; }
        break;
    case ORCH_UI_SEQUENCE:
        if(enc==0u) { uint8_t root=wrap(u->tonnetz_state->root_pc,12u,d); u->tonnetz_state->root_pc=root; u->tonnetz->root_pc=root; return 1; }
        if(enc==1u) { u->tonnetz->steps[u->selected_step%u->tonnetz->step_count].transform=wrap(u->tonnetz->steps[u->selected_step%u->tonnetz->step_count].transform,4u,d); return 1; }
        if(enc==2u) { orch_tonnetz_step_t *st=&u->tonnetz->steps[u->selected_step%u->tonnetz->step_count]; st->velocity=clamp7((int32_t)st->velocity+d); return 1; }
        if(enc==3u) { orch_tonnetz_step_t *st=&u->tonnetz->steps[u->selected_step%u->tonnetz->step_count]; v=(int16_t)st->gate+d; if(v<0)v=0;if(v>100)v=100;st->gate=(uint8_t)v;return 1; }
        break;
    case ORCH_UI_ARP:
        if(enc==0u) { u->arp_pattern->mode=wrap(u->arp_pattern->mode,5u,d); return 1; }
        if(enc==1u) {
            static const uint16_t ticks[5]={6u,12u,24u,48u,96u};
            static const uint16_t frames[5]={2756u,5512u,11025u,22050u,44100u};
            uint8_t i=0u; while(i<4u&&u->arp_pattern->step_ticks!=ticks[i]) ++i;
            i=wrap(i,5u,d); u->arp_pattern->step_ticks=ticks[i]; u->arp_pattern->step_frames=frames[i]; return 1;
        }
        if(enc==2u) { u->arp_pattern->octave_span=wrap(u->arp_pattern->octave_span,4u,d); return 1; }
        if(enc==3u) { v=(int16_t)u->arp_pattern->gate+d;if(v<0)v=0;if(v>100)v=100;u->arp_pattern->gate=(uint8_t)v;return 1; }
        break;
    case ORCH_UI_SPACE:
        orch_space_control_turn(u->space,enc,d); return 1;
    default: break;
    }
    return 0;
}
