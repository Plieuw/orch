/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_conductor.h"
#include <string.h>

static int32_t frame_delta(uint32_t a,uint32_t b)
{
    return (int32_t)(a-b);
}
static int queue_insert(orch_conductor_t *c,const orch_event_t *event)
{
    uint8_t i;
    if(c->queue_count>=ORCH_CONDUCTOR_QUEUE_CAPACITY) {
        c->dropped_events++;
        return 0;
    }
    i=c->queue_count;
    while(i>0u && frame_delta(c->queue[i-1u].target_frame,event->target_frame)>0) {
        c->queue[i]=c->queue[i-1u];
        --i;
    }
    c->queue[i]=*event;
    c->queue_count++;
    return 1;
}
static int queue_note_pair(orch_conductor_t *c,const orch_event_t *on)
{
    orch_event_t off;
    uint8_t needed=on->duration_frames?2u:1u;
    if((uint16_t)c->queue_count+needed>ORCH_CONDUCTOR_QUEUE_CAPACITY) {
        c->dropped_events++;
        return 0;
    }
    (void)queue_insert(c,on);
    if(!on->duration_frames) return 1;
    off=*on;
    off.type=ORCH_EVENT_NOTE_OFF;
    off.target_frame=on->target_frame+on->duration_frames;
    off.duration_frames=0u;
    off.duration_ticks=0u;
    (void)queue_insert(c,&off);
    return 1;
}
static void schedule_generated(orch_conductor_t *c,const orch_event_t *events,
                               uint8_t count,uint8_t include_offs)
{
    uint8_t i,needed=0u;
    for(i=0u;i<count;i++) {
        if(include_offs && events[i].type==ORCH_EVENT_NOTE_ON) needed=(uint8_t)(needed+2u);
        else if(!include_offs) needed++;
    }
    if((uint16_t)c->queue_count+needed>ORCH_CONDUCTOR_QUEUE_CAPACITY) {
        c->dropped_events++;
        return;
    }
    for(i=0u;i<count;i++) {
        if(events[i].type==ORCH_EVENT_NOTE_ON) {
            if(include_offs) (void)queue_note_pair(c,&events[i]);
            else (void)queue_insert(c,&events[i]);
        } else if(!include_offs) {
            (void)queue_insert(c,&events[i]);
        }
    }
}
void orch_conductor_init(orch_conductor_t *c)
{
    uint8_t i;
    if(!c) return;
    memset(c,0,sizeof(*c));
    orch_engine_init(&c->engine);
    orch_tonnetz_config_init(&c->tonnetz_config);
    orch_tonnetz_init(&c->tonnetz,&c->tonnetz_config);
    orch_arp_pattern_config_init(&c->arp_config);
    orch_arp_pattern_init(&c->arp);
    orch_arp_config_init(&c->ornament_config);
    orch_arp_init(&c->ornament);
    for(i=0u;i<ORCH_MAX_PARTS;i++) c->part_preset[i]=ORCH_PRESET_VIOLIN;
    c->arp_steps=4u;
}
int orch_conductor_set_part_preset(orch_conductor_t *c,uint8_t part,
                                   orch_preset_id_t preset)
{
    if(!c || part>=ORCH_MAX_PARTS || !orch_preset_get(preset)) return 0;
    if(!orch_preset_apply(&c->engine,part,preset)) return 0;
    c->part_preset[part]=preset;
    return 1;
}
void orch_conductor_set_tonnetz(orch_conductor_t *c,const orch_tonnetz_config_t *config)
{
    if(!c || !config) return;
    c->tonnetz_config=*config;
    orch_tonnetz_init(&c->tonnetz,&c->tonnetz_config);
}
void orch_conductor_set_sequence(orch_conductor_t *c,uint8_t enabled,
                                 uint32_t step_frames,uint32_t step_ticks)
{
    if(!c) return;
    c->sequence_enabled=(uint8_t)(enabled && step_frames && step_ticks);
    c->sequence_step_frames=step_frames;
    c->sequence_step_ticks=step_ticks;
    c->next_sequence_frame=c->frame;
    c->sequence_tick=0u;
}
void orch_conductor_set_arp_steps(orch_conductor_t *c,uint8_t steps)
{
    if(!c) return;
    c->arp_steps=steps>ORCH_ARP_PATTERN_MAX_STEPS?ORCH_ARP_PATTERN_MAX_STEPS:steps;
    if(!c->arp_steps) c->arp_steps=1u;
}
void orch_conductor_set_arp(orch_conductor_t *c,uint8_t enabled,
                            const orch_arp_pattern_config_t *config)
{
    if(!c) return;
    c->arp_enabled=(uint8_t)(enabled!=0u);
    if(config) c->arp_config=*config;
    orch_arp_pattern_init(&c->arp);
}
void orch_conductor_set_ornaments(orch_conductor_t *c,uint8_t enabled,
                                  const orch_arp_config_t *config)
{
    if(!c) return;
    c->ornaments_enabled=(uint8_t)(enabled!=0u);
    if(config) c->ornament_config=*config;
    orch_arp_init(&c->ornament);
}
static uint8_t schedule_ornamented(orch_conductor_t *c,
                                   const orch_event_t *notes,uint8_t count)
{
    uint8_t i,used=0u;
    orch_event_t generated[ORCH_ARP_MAX_EVENTS];
    if(!c->ornaments_enabled) {
        schedule_generated(c,notes,count,1u);
        return count;
    }
    for(i=0u;i<count;i++) {
        orch_arp_context_t context;
        uint8_t n;
        if(notes[i].type!=ORCH_EVENT_NOTE_ON) continue;
        context.family=(uint8_t)c->engine.part_family[notes[i].part];
        n=orch_arp_articulate(&c->ornament,&c->ornament_config,&context,
                              &notes[i],generated,ORCH_ARP_MAX_EVENTS);
        if(n) schedule_generated(c,generated,n,0u);
        used=(uint8_t)(used+n);
    }
    return used;
}
uint8_t orch_conductor_sequence_step(orch_conductor_t *c,uint32_t frame,
                                     uint32_t tick,uint32_t step_frames,
                                     uint32_t step_ticks)
{
    orch_event_t chord[ORCH_TONNETZ_LANES];
    uint8_t n;
    if(!c) return 0u;
    n=orch_tonnetz_next_step(&c->tonnetz,&c->tonnetz_config,frame,tick,
                             step_frames,step_ticks,chord,ORCH_TONNETZ_LANES);
    if(!n) return 0u;
    if(c->arp_enabled) {
        orch_event_t pattern[ORCH_ARP_PATTERN_MAX_STEPS*2u];
        uint8_t generated=orch_arp_pattern_generate(&c->arp,&c->arp_config,
            chord,n,frame,tick,c->arp_steps,pattern,
            ORCH_ARP_PATTERN_MAX_STEPS*2u);
        (void)schedule_ornamented(c,pattern,generated);
    } else {
        (void)schedule_ornamented(c,chord,n);
    }
    return n;
}
int orch_conductor_schedule(orch_conductor_t *c,const orch_event_t *event)
{
    orch_event_t generated[ORCH_ARP_MAX_EVENTS];
    orch_arp_context_t context;
    uint8_t n;
    if(!c || !event || event->part>=ORCH_MAX_PARTS) return 0;
    if(event->type==ORCH_EVENT_NOTE_OFF) return queue_insert(c,event);
    if(event->type!=ORCH_EVENT_NOTE_ON) return 0;
    if(!c->ornaments_enabled || !event->duration_frames)
        return queue_note_pair(c,event);
    context.family=(uint8_t)c->engine.part_family[event->part];
    n=orch_arp_articulate(&c->ornament,&c->ornament_config,&context,event,
                          generated,ORCH_ARP_MAX_EVENTS);
    schedule_generated(c,generated,n,0u);
    return n!=0u;
}
void orch_conductor_control_change(orch_conductor_t *c,uint8_t part,
                                   uint8_t controller,uint8_t value)
{
    if(c) orch_engine_control_change(&c->engine,part,controller,value);
}
void orch_conductor_all_notes_off(orch_conductor_t *c,uint8_t part)
{
    if(c) orch_engine_all_notes_off(&c->engine,part);
}
static void apply_event(orch_conductor_t *c,const orch_event_t *e)
{
    if(e->type==ORCH_EVENT_NOTE_ON &&
       c->part_preset[e->part]<ORCH_PRESET_COUNT &&
       orch_preset_get(c->part_preset[e->part])->family==ORCH_FAMILY_PERCUSSION) {
        const orch_instrument_preset_t *p=orch_preset_get(c->part_preset[e->part]);
        (void)orch_engine_note_on_percussion(&c->engine,e->note_id,e->pitch,
            e->velocity,e->part,p->percussion_body,p->percussion_noise,
            p->percussion_brightness);
    } else {
        (void)orch_engine_apply_event(&c->engine,e);
    }
}
void orch_conductor_render(orch_conductor_t *c,int16_t *out,uint16_t frames)
{
    uint16_t rendered=0u;
    if(!c || !out) return;
    while(rendered<frames) {
        uint16_t chunk=(uint16_t)(frames-rendered);
        if(c->sequence_enabled &&
           frame_delta(c->next_sequence_frame,c->frame)<=0) {
            (void)orch_conductor_sequence_step(c,c->next_sequence_frame,
                c->sequence_tick,c->sequence_step_frames,c->sequence_step_ticks);
            c->next_sequence_frame+=c->sequence_step_frames;
            c->sequence_tick+=c->sequence_step_ticks;
            continue;
        }
        if(c->sequence_enabled) {
            int32_t until_sequence=frame_delta(c->next_sequence_frame,c->frame);
            if(until_sequence>0 && (uint32_t)until_sequence<chunk)
                chunk=(uint16_t)until_sequence;
        }
        if(c->queue_count) {
            int32_t until=frame_delta(c->queue[0].target_frame,c->frame);
            if(until<=0) {
                orch_event_t event=c->queue[0];
                uint8_t i;
                for(i=1u;i<c->queue_count;i++) c->queue[i-1u]=c->queue[i];
                c->queue_count--;
                apply_event(c,&event);
                continue;
            }
            if((uint32_t)until<chunk) chunk=(uint16_t)until;
        }
        if(chunk) {
            orch_engine_render(&c->engine,&out[(uint32_t)rendered*2u],chunk);
            rendered=(uint16_t)(rendered+chunk);
            c->frame+=chunk;
        }
    }
}
