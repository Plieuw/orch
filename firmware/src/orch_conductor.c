/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_conductor.h"
#include <string.h>

static int32_t frame_delta(uint32_t a,uint32_t b)
{
    return (int32_t)(a-b);
}
static uint8_t clamp_midi(uint8_t value) { return value>127u?127u:value; }
static uint8_t scaled_midi(uint8_t a,uint8_t b)
{
    return (uint8_t)(((uint16_t)a*(uint16_t)b+63u)/127u);
}
static void refresh_player_expression(orch_conductor_t *c,uint8_t part)
{
    orch_player_state_t *p=&c->players[part];
    orch_section_state_t *s=&c->sections[p->section];
    uint8_t value=scaled_midi(p->expression,s->expression);
    if(c->phrase_enabled && p->section<ORCH_FAMILY_COUNT)
        value=scaled_midi(value,c->phrase_gain[p->section]);
    orch_engine_control_change(&c->engine,part,11u,value);
}

/* A compact phrase envelope: gather energy through the phrase, then release
   toward its close. Family offsets preserve each section's natural response. */
static void update_phrase(orch_conductor_t *c,uint8_t previous_root,
                          uint8_t previous_minor,uint8_t step_velocity)
{
    uint8_t i,pos,len,base,change=0u;
    uint32_t absolute_step=c->tonnetz.step_index-1u;
    uint8_t measure_steps=c->steps_per_measure?c->steps_per_measure:4u;
    len=c->phrase_length_steps?c->phrase_length_steps:16u;
    pos=(uint8_t)(absolute_step%len);
    c->measure_position=(uint8_t)(absolute_step%measure_steps);
    c->measure_index=(uint16_t)(absolute_step/measure_steps);
    c->phrase_position=pos;
    c->phrase_start=(uint8_t)(pos==0u);
    c->phrase_end=(uint8_t)(pos==(uint8_t)(len-1u));
    if(!c->phrase_enabled) {
        for(i=0u;i<ORCH_FAMILY_COUNT;i++) c->phrase_gain[i]=127u;
        for(i=0u;i<ORCH_MAX_PARTS;i++) refresh_player_expression(c,i);
        return;
    }
    if(c->tonnetz.root_pc!=previous_root || c->tonnetz.minor!=previous_minor) {
        change=20u;
        c->phrase_harmonic_change=1u;
    } else c->phrase_harmonic_change=0u;
    if(c->phrase_start) {
        /* Carry only a bounded memory of the previous phrase, never its notes. */
        c->phrase_memory_tension=c->phrase_peak_tension;
        if(c->phrase_memory_tension>=28u && change)
            c->phrase_transition=ORCH_PHRASE_TRANSITION_ANSWER;
        else if(c->phrase_memory_tension>=28u)
            c->phrase_transition=ORCH_PHRASE_TRANSITION_CARRY;
        else if(change)
            c->phrase_transition=ORCH_PHRASE_TRANSITION_TURN;
        else if(c->phrase_memory_tension)
            c->phrase_transition=ORCH_PHRASE_TRANSITION_RELEASE;
        else c->phrase_transition=ORCH_PHRASE_TRANSITION_REST;
        c->phrase_peak_tension=0u;
        c->phrase_harmonic_change=0u;
        c->phrase_role=ORCH_PHRASE_OPENING;
        c->phrase_tension=(uint8_t)(c->phrase_memory_tension/4u);
    } else {
        c->phrase_tension=(uint8_t)(c->phrase_tension>4u?c->phrase_tension-4u:0u);
    }
    if(change>c->phrase_tension) c->phrase_tension=change;
    if(step_velocity>100u) {
        uint8_t accent=(uint8_t)((step_velocity-100u)/2u);
        if((uint16_t)c->phrase_tension+accent>40u) c->phrase_tension=40u;
        else c->phrase_tension=(uint8_t)(c->phrase_tension+accent);
    }
    if(c->phrase_tension>c->phrase_peak_tension)
        c->phrase_peak_tension=c->phrase_tension;
    if(c->phrase_end) c->phrase_role=ORCH_PHRASE_CLOSE;
    else if(c->phrase_start) c->phrase_role=ORCH_PHRASE_OPENING;
    else if(c->phrase_tension>=28u) c->phrase_role=ORCH_PHRASE_CLIMAX;
    else if(pos>=(uint8_t)(len/2u) && c->phrase_harmonic_change)
        c->phrase_role=ORCH_PHRASE_RESPONSE;
    else c->phrase_role=ORCH_PHRASE_CONTINUATION;
    if(c->phrase_end) c->previous_phrase_role=c->phrase_role;
    if(len<=1u) base=112u;
    else if(pos<=((len*2u)/3u))
        base=(uint8_t)(92u+(35u*pos)/((len*2u)/3u?((len*2u)/3u):1u));
    else {
        uint8_t tail=(uint8_t)(len-1u-(uint8_t)((len*2u)/3u));
        uint8_t into=(uint8_t)(pos-(uint8_t)((len*2u)/3u));
        base=(uint8_t)(127u-(25u*into)/(tail?tail:1u));
    }
    for(i=0u;i<ORCH_FAMILY_COUNT;i++) {
        uint16_t gain=base;
        switch((orch_family_t)i) {
        case ORCH_FAMILY_STRINGS: /* bow arc carries unresolved energy */
            gain+=c->phrase_tension/5u;
            if(c->phrase_role==ORCH_PHRASE_CLOSE) gain+=2u;
            if(c->phrase_transition==ORCH_PHRASE_TRANSITION_CARRY && pos<len/3u)
                gain+=3u;
            break;
        case ORCH_FAMILY_WOODWINDS: /* answer a previous phrase's harmonic turn */
            if(pos<len/3u) gain+=3u;
            if(c->phrase_role==ORCH_PHRASE_RESPONSE ||
               c->phrase_transition==ORCH_PHRASE_TRANSITION_ANSWER)
                gain+=8u;
            break;
        case ORCH_FAMILY_BRASS: /* hold back after release; join carried climax */
            gain+=(uint16_t)(c->phrase_tension/2u);
            if(c->phrase_role!=ORCH_PHRASE_CLIMAX &&
               c->phrase_transition!=ORCH_PHRASE_TRANSITION_CARRY &&
               c->phrase_transition!=ORCH_PHRASE_TRANSITION_ANSWER)
                gain=gain>4u?gain-4u:0u;
            break;
        case ORCH_FAMILY_CONTINUO: /* keep plucked attacks transparent */
            gain=(gain+108u)/2u;
            break;
        default: break;
        }
        c->phrase_gain[i]=(uint8_t)(gain>127u?127u:gain);
    }
    for(i=0u;i<ORCH_MAX_PARTS;i++) refresh_player_expression(c,i);
}

static uint8_t divisi_target_for_pitch(orch_conductor_t *c,uint8_t section,
                                       uint8_t pitch)
{
    uint8_t i,count=0u,best_count=0u,best=0u;
    uint16_t best_score=0xffffu;
    uint8_t ties[ORCH_MAX_PARTS];
    for(i=0u;i<ORCH_MAX_PARTS;i++) {
        const orch_instrument_preset_t *preset;
        uint16_t center,score=0u;
        if(!(c->sections[section].player_mask&(uint8_t)(1u<<i)) ||
           !c->players[i].enabled) continue;
        preset=orch_preset_get(c->part_preset[i]);
        if(preset) {
            center=(uint16_t)(preset->range_low+preset->range_high)/2u;
            score=(uint16_t)(pitch>center?pitch-center:center-pitch);
            if(pitch<preset->range_low)
                score=(uint16_t)(score+24u+(preset->range_low-pitch)*2u);
            else if(pitch>preset->range_high)
                score=(uint16_t)(score+24u+(pitch-preset->range_high)*2u);
        } else score=(uint16_t)(pitch>64u?pitch-64u:64u-pitch);
        if(score<best_score) {
            best_score=score; best_count=0u;
        }
        if(score==best_score && best_count<ORCH_MAX_PARTS)
            ties[best_count++]=i;
    }
    if(!best_count) return 0xffu;
    best=ties[c->sections[section].divisi_cursor%best_count];
    c->sections[section].divisi_cursor=(uint8_t)(c->sections[section].divisi_cursor+1u);
    (void)count;
    return best;
}

static int queue_note_pair(orch_conductor_t *c,const orch_event_t *on);
static void schedule_generated(orch_conductor_t *c,const orch_event_t *events,uint8_t count,uint8_t include_offs);
typedef struct {
    uint8_t note[3];
    uint8_t velocity[3];
    uint8_t gate[3];
} orch_drum_step_t;
#define D0 { {0u,0u,0u}, {0u,0u,0u}, {0u,0u,0u} }
#define D1(a,av,ag) { {a,0u,0u}, {av,0u,0u}, {ag,0u,0u} }
#define D2(a,b,av,bv,ag,bg) { {a,b,0u}, {av,bv,0u}, {ag,bg,0u} }
#define D3(a,b,d,av,bv,dv,ag,bg,dg) { {a,b,d}, {av,bv,dv}, {ag,bg,dg} }
/* Every hit owns its velocity and gate. Empty cells cost only a zero test. */
static const orch_drum_step_t s_drum_patterns[ORCH_DRUM_PATTERN_COUNT][16] = {
    { /* orchestral: sparse punctuation, low drum and cymbal bookends */
      D3(48u,36u,49u,112u,104u,96u,82u,78u,72u),
      D0,D0,D0,D1(38u,78u,62u),D0,D0,D0,
      D3(45u,36u,51u,108u,96u,88u,80u,76u,68u),
      D0,D0,D0,D1(38u,82u,62u),D0,D0,D0
    },
    { /* march: strong-beat bass/cymbal, backbeat snare */
      D2(36u,51u,112u,94u,76u,68u),D0,D0,D0,
      D1(38u,88u,58u),D0,D0,D0,
      D2(36u,51u,108u,92u,74u,66u),D0,D0,D0,
      D1(38u,92u,58u),D0,D0,D0
    },
    { /* timpani: measured rising/falling phrase */
      D2(41u,52u,112u,88u,92u,72u),D0,D0,D0,
      D1(43u,84u,78u),D0,D0,D0,
      D1(45u,92u,78u),D0,D0,D0,
      D1(48u,108u,84u),D0,D0,D0
    },
    { /* texture: alternating woodblock/tambourine with triangle pickup */
      D1(76u,76u,48u),D0,D1(54u,58u,36u),D0,
      D1(77u,82u,48u),D0,D1(54u,62u,36u),D0,
      D1(76u,78u,48u),D0,D1(54u,58u,36u),D0,
      D1(77u,86u,48u),D0,D1(80u,92u,58u),D0
    },
    { /* roll: explicit crescendo and shorter gates toward the cadence */
      D1(38u,48u,48u),D1(38u,52u,46u),D1(38u,56u,44u),D1(38u,60u,42u),
      D1(38u,64u,40u),D1(38u,68u,38u),D1(38u,72u,36u),D1(38u,76u,34u),
      D1(38u,80u,32u),D1(38u,84u,30u),D1(38u,88u,28u),D1(38u,92u,26u),
      D1(38u,98u,24u),D1(38u,104u,22u),D1(38u,112u,20u),D1(38u,120u,18u)
    }
    ,{ /* waltz: three-beat bass and light snare answer */
      D2(36u,49u,106u,76u,74u,54u),D0,D0,D0,
      D1(54u,58u,34u),D0,D0,D0,
      D2(36u,49u,82u,70u,66u,50u),D0,D0,D0,
      D1(38u,72u,52u),D0,D0,D0
    },
    { /* ostinato: steady low pulse with quiet high ticks */
      D2(36u,76u,94u,48u,58u,30u),D1(76u,42u,28u),D2(36u,76u,72u,44u,52u,28u),D1(76u,42u,28u),
      D2(36u,76u,88u,48u,56u,30u),D1(76u,42u,28u),D2(36u,76u,70u,44u,50u,28u),D1(76u,42u,28u),
      D2(36u,76u,92u,48u,56u,30u),D1(76u,42u,28u),D2(36u,76u,72u,44u,52u,28u),D1(76u,42u,28u),
      D2(36u,76u,86u,48u,54u,30u),D1(76u,42u,28u),D2(36u,76u,70u,44u,50u,28u),D1(76u,42u,28u)
    },
    { /* syncopated: off-beat snare and alternating low accents */
      D1(36u,104u,68u),D0,D1(38u,68u,42u),D0,
      D1(36u,72u,56u),D1(38u,82u,42u),D0,D1(51u,72u,48u),
      D1(36u,98u,68u),D0,D1(38u,70u,42u),D1(54u,54u,32u),
      D0,D1(38u,88u,44u),D0,D1(51u,80u,48u)
    },
    { /* processional: broad low strokes and restrained cymbal markers */
      D2(41u,49u,108u,78u,90u,72u),D0,D0,D0,
      D1(38u,72u,58u),D0,D0,D0,
      D2(43u,49u,92u,68u,82u,66u),D0,D0,D0,
      D1(38u,78u,58u),D0,D0,D0
    },
    { /* mallet: tuned bars with alternating wooden pulse */
      D1(82u,84u,54u),D0,D1(76u,58u,32u),D0,
      D1(84u,72u,50u),D0,D1(77u,62u,32u),D0,
      D1(86u,88u,54u),D0,D1(76u,58u,32u),D0,
      D1(84u,76u,50u),D0,D1(80u,94u,58u),D0
    },
    { /* bells: spaced bell/chime punctuation */
      D1(82u,104u,86u),D0,D0,D0,
      D0,D0,D1(84u,72u,72u),D0,
      D1(86u,92u,84u),D0,D0,D0,
      D0,D1(84u,66u,62u),D0,D0
    },
    { /* timpani cadence: rising register then tonic-like close */
      D1(41u,84u,82u),D0,D0,D0,
      D1(43u,90u,82u),D0,D0,D0,
      D1(45u,98u,86u),D0,D1(48u,108u,90u),D0,
      D2(48u,52u,120u,92u,94u,78u),D0,D0,D0
    },
    { /* cymbal swell: soft roll-like texture into a strong accent */
      D1(51u,30u,24u),D1(51u,36u,24u),D1(51u,42u,24u),D1(51u,48u,24u),
      D1(51u,54u,24u),D1(51u,62u,24u),D1(51u,70u,24u),D1(51u,78u,24u),
      D1(51u,86u,24u),D1(51u,94u,24u),D1(51u,102u,24u),D1(51u,110u,24u),
      D1(49u,120u,92u),D0,D0,D0
    },
    { /* snare rudiment: alternating singles and doubles */
      D1(38u,86u,42u),D0,D1(38u,62u,34u),D1(38u,62u,34u),
      D1(38u,92u,42u),D0,D1(38u,66u,34u),D1(38u,66u,34u),
      D1(38u,98u,42u),D0,D1(38u,70u,34u),D1(38u,70u,34u),
      D1(38u,108u,48u),D1(38u,74u,30u),D1(38u,80u,30u),D1(38u,88u,30u)
    },
    { /* chamber: sparse woodblock, triangle and tambourine */
      D1(76u,68u,36u),D0,D0,D1(54u,44u,26u),
      D0,D0,D1(80u,78u,44u),D0,
      D1(77u,70u,36u),D0,D1(54u,48u,26u),D0,
      D0,D1(80u,92u,50u),D0,D0
    },
    { /* cinematic: low drum foundation with spaced metallic punctuation */
      D2(36u,49u,116u,96u,84u,76u),D0,D0,D0,
      D1(41u,78u,74u),D0,D0,D1(51u,70u,60u),
      D2(36u,49u,104u,86u,80u,72u),D0,D1(38u,76u,54u),D0,
      D2(48u,52u,120u,100u,90u,78u),D0,D0,D1(49u,112u,86u)
    }
};
#undef D0
#undef D1
#undef D2
#undef D3
static const char *const s_drum_pattern_names[ORCH_DRUM_PATTERN_COUNT] = {
    "Orchestral", "March", "Timpani", "Texture", "Roll",
    "Waltz", "Ostinato", "Syncopated", "Processional", "Mallet",
    "Bells", "Timpani Cadence", "Cymbal Swell", "Snare Rudiment",
    "Chamber", "Cinematic"
};
const char *orch_conductor_get_drum_pattern_name(orch_drum_pattern_t pattern)
{
    return pattern<ORCH_DRUM_PATTERN_COUNT?s_drum_pattern_names[pattern]:"";
}
static int percussion_part(const orch_conductor_t *c)
{
    uint8_t i;
    for(i=0u;i<ORCH_MAX_PARTS;i++)
        if(c->part_midi_channel[i]==ORCH_MIDI_CHANNEL_DRUMS &&
           c->players[i].enabled && c->sections[ORCH_FAMILY_PERCUSSION].enabled)
            return (int)i;
    return -1;
}
static uint8_t drum_arp_velocity(uint8_t base,uint8_t mode,
                                  uint8_t index,uint8_t count)
{
    uint16_t scale=100u;
    if(count>1u) {
        switch((orch_arp_pattern_mode_t)mode) {
        case ORCH_ARP_PATTERN_UP:
            scale=(uint16_t)(80u+(20u*index)/(count-1u));
            break;
        case ORCH_ARP_PATTERN_DOWN:
            scale=(uint16_t)(100u-(20u*index)/(count-1u));
            break;
        case ORCH_ARP_PATTERN_UP_DOWN: {
            uint8_t half=(uint8_t)(count/2u);
            uint8_t distance=index<=half?index:(uint8_t)(count-1u-index);
            scale=(uint16_t)(80u+(half?20u*distance/half:20u));
            break;
        }
        case ORCH_ARP_PATTERN_ROTATE:
            scale=(index%3u)==0u?100u:((index%3u)==1u?78u:88u);
            break;
        case ORCH_ARP_PATTERN_DOWN_UP:
            scale=(uint16_t)(100u-(20u*(index<=count/2u?index:count-1u-index))/(count/2u?count/2u:1u));
            break;
        case ORCH_ARP_PATTERN_PAIRS:
            scale=(index&1u)?78u:100u;
            break;
        case ORCH_ARP_PATTERN_OCTAVE_ALTERNATE:
            scale=(index&1u)?82u:100u;
            break;
        case ORCH_ARP_PATTERN_CONVERGE:
            scale=(index&1u)?84u:100u;
            break;
        case ORCH_ARP_PATTERN_DIVERGE:
            scale=(index&1u)?100u:84u;
            break;
        case ORCH_ARP_PATTERN_AS_PLAYED:
        default:
            scale=100u;
            break;
        }
    }
    return (uint8_t)(((uint16_t)base*scale+50u)/100u);
}
static uint8_t schedule_drum_step(orch_conductor_t *c,uint8_t part,uint8_t step,
                                  uint32_t frame,uint32_t tick,
                                  uint32_t step_frames,uint32_t step_ticks)
{
    uint8_t slot,hits=0u;
    const orch_drum_step_t *pattern=&s_drum_patterns[c->drum_pattern][step&15u];
    uint8_t subdivisions=c->arp_enabled?(c->arp_steps>8u?8u:c->arp_steps):1u;
    uint8_t arp_gate=c->arp_config.gate>100u?100u:c->arp_config.gate;
    uint32_t interval_frames,interval_ticks;
    if(!subdivisions) subdivisions=1u;
    interval_frames=step_frames/subdivisions;
    interval_ticks=step_ticks/subdivisions;
    if(!interval_frames) interval_frames=1u;
    if(!interval_ticks) interval_ticks=1u;
    for(slot=0u;slot<3u;slot++) {
        uint8_t note=pattern->note[slot],velocity=pattern->velocity[slot],rep;
        uint8_t hit_gate=pattern->gate[slot];
        if(!note || !velocity || !hit_gate) continue;
        for(rep=0u;rep<subdivisions;rep++) {
            orch_event_t event;
            uint32_t duration;
            memset(&event,0,sizeof(event));
            event.type=ORCH_EVENT_NOTE_ON;
            event.source=c->arp_enabled?ORCH_EVENT_SOURCE_ARP:ORCH_EVENT_SOURCE_SEQUENCE;
            event.pitch=note;
            event.velocity=c->arp_enabled?
                drum_arp_velocity(velocity,c->arp_config.mode,rep,subdivisions):velocity;
            event.part=part;
            event.target_frame=frame+(uint32_t)rep*interval_frames;
            event.musical_tick=tick+(uint32_t)rep*interval_ticks;
            duration=(interval_frames*(uint32_t)hit_gate)/100u;
            if(c->arp_enabled) duration=(duration*arp_gate)/100u;
            if(duration>=interval_frames && interval_frames>1u)
                duration=interval_frames-1u;
            if(!duration) duration=1u;
            event.duration_frames=duration;
            event.duration_ticks=(uint32_t)((interval_ticks*(uint32_t)hit_gate*
                                   (c->arp_enabled?arp_gate:100u))/10000u);
            event.note_id=c->next_drum_note_id++;
            event.source_event_id=event.note_id^0x01000000u;
            event.parent_event_id=event.source_event_id;
            if(queue_note_pair(c,&event)) hits++;
        }
    }
    return hits;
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

static int route_event(orch_conductor_t *c,const orch_event_t *input,orch_event_t *output)
{
    uint8_t section,i,target=0u;
    if(input->type==ORCH_EVENT_NOTE_OFF) {
        for(i=0u;i<ORCH_CONDUCTOR_ROUTE_CAPACITY;i++)
            if(c->note_routes[i].active && c->note_routes[i].note_id==input->note_id) {
                *output=*input;
                output->part=c->note_routes[i].part;
                return 1;
            }
        *output=*input;
        return input->part<ORCH_MAX_PARTS;
    }
    if(input->type!=ORCH_EVENT_NOTE_ON || input->part>=ORCH_MAX_PARTS) return 0;
    section=c->players[input->part].section;
    if(section>=ORCH_FAMILY_COUNT || !c->sections[section].enabled) return 0;
    if(!c->players[input->part].enabled) return 0;
    if(!c->sections[section].divisi_enabled) {
        *output=*input;
        output->section=section;
        output->player=input->part;
        return 1;
    }
    target=divisi_target_for_pitch(c,section,(uint8_t)input->pitch);
    if(target>=ORCH_MAX_PARTS) return 0;
    for(i=0u;i<ORCH_CONDUCTOR_ROUTE_CAPACITY;i++)
        if(!c->note_routes[i].active) break;
    if(i>=ORCH_CONDUCTOR_ROUTE_CAPACITY) { c->dropped_events++; return 0; }
    c->note_routes[i].active=1u;
    c->note_routes[i].note_id=input->note_id;
    c->note_routes[i].part=target;
    *output=*input;
    output->part=target;
    output->player=target;
    output->section=section;
    return 1;
}

static int queue_note_pair(orch_conductor_t *c,const orch_event_t *on)
{
    orch_event_t off,routed;
    uint8_t needed=on->duration_frames?2u:1u;
    if((uint16_t)c->queue_count+needed>ORCH_CONDUCTOR_QUEUE_CAPACITY) {
        c->dropped_events++;
        return 0;
    }
    if(!route_event(c,on,&routed)) return 0;
    (void)queue_insert(c,&routed);
    if(!on->duration_frames) return 1;
    off=routed;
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
            else {
                orch_event_t routed;
                if(route_event(c,&events[i],&routed)) (void)queue_insert(c,&routed);
            }
        } else if(!include_offs) {
            orch_event_t routed;
            if(route_event(c,&events[i],&routed)) (void)queue_insert(c,&routed);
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
    for(i=0u;i<ORCH_FAMILY_COUNT;i++) {
        c->sections[i].enabled=1u;
        c->sections[i].expression=127u;
        c->sections[i].velocity_scale=127u;
        c->sections[i].articulation=ORCH_ARTICULATION_NORMAL;
    }
    for(i=0u;i<ORCH_MAX_PARTS;i++) {
        c->part_preset[i]=ORCH_PRESET_VIOLIN;
        c->part_midi_channel[i]=0u;
        c->players[i].enabled=1u;
        c->players[i].section=ORCH_FAMILY_STRINGS;
        c->players[i].expression=127u;
        c->players[i].velocity_scale=127u;
        c->sections[ORCH_FAMILY_STRINGS].player_mask|=(uint8_t)(1u<<i);
    }
    c->arp_steps=4u;
    c->phrase_enabled=1u;
    c->phrase_length_steps=16u;
    c->steps_per_measure=4u;
    for(i=0u;i<ORCH_FAMILY_COUNT;i++) c->phrase_gain[i]=127u;
    c->drum_pattern=ORCH_DRUM_PATTERN_ORCHESTRAL;
    c->next_drum_note_id=0x50000000u;
}
void orch_conductor_get_status(const orch_conductor_t *c,
                               orch_conductor_status_t *status)
{
    uint8_t i,v;
    if(!c || !status) return;
    memset(status,0,sizeof(*status));
    status->active_voices=orch_engine_active_voices(&c->engine);
    status->phrase_enabled=c->phrase_enabled;
    status->phrase_position=c->phrase_position;
    status->phrase_length_steps=c->phrase_length_steps;
    status->phrase_role=c->phrase_role;
    status->previous_phrase_role=c->previous_phrase_role;
    status->phrase_transition=c->phrase_transition;
    status->phrase_tension=c->phrase_tension;
    status->phrase_peak_tension=c->phrase_peak_tension;
    status->phrase_memory_tension=c->phrase_memory_tension;
    status->measure_position=c->measure_position;
    status->measure_index=c->measure_index;
    status->dropped_events=c->dropped_events;
    status->voice_steals=c->engine.voice_steals;
    for(i=0u;i<ORCH_MAX_PARTS;i++) {
        const orch_player_state_t *player=&c->players[i];
        const orch_section_state_t *section=&c->sections[player->section];
        orch_player_snapshot_t *out=&status->players[i];
        out->enabled=player->enabled;
        out->family=player->section;
        out->preset=(uint8_t)c->part_preset[i];
        out->active_notes=player->active_notes;
        out->expression=player->expression;
        out->velocity_scale=player->velocity_scale;
        out->section_expression=section->expression;
        out->section_enabled=section->enabled;
        out->divisi_enabled=section->divisi_enabled;
        for(v=0u;v<ORCH_MAX_VOICES;v++)
            if(c->engine.voices[v].active && c->engine.voices[v].part==i &&
               out->active_voices<255u)
                out->active_voices++;
    }
}

int orch_conductor_set_part_preset(orch_conductor_t *c,uint8_t part,
                                   orch_preset_id_t preset)
{
    if(!c || part>=ORCH_MAX_PARTS || !orch_preset_get(preset)) return 0;
    if(!orch_preset_apply(&c->engine,part,preset)) return 0;
    c->sections[c->players[part].section].player_mask&=(uint8_t)~(1u<<part);
    c->players[part].section=(uint8_t)orch_preset_get(preset)->family;
    c->sections[c->players[part].section].player_mask|=(uint8_t)(1u<<part);
    c->part_preset[part]=preset;
    c->part_midi_channel[part]=(orch_preset_get(preset)->family==ORCH_FAMILY_PERCUSSION)?ORCH_MIDI_CHANNEL_DRUMS:0u;
    refresh_player_expression(c,part);
    return 1;
}


void orch_conductor_set_drum_pattern(orch_conductor_t *c,orch_drum_pattern_t pattern)
{
    if(c && pattern<ORCH_DRUM_PATTERN_COUNT) c->drum_pattern=(uint8_t)pattern;
}
uint8_t orch_conductor_get_part_midi_channel(const orch_conductor_t *c,uint8_t part)
{
    if(!c || part>=ORCH_MAX_PARTS) return 0xffu;
    return c->part_midi_channel[part];
}

void orch_conductor_set_section_expression(orch_conductor_t *c,uint8_t section,uint8_t value)
{
    uint8_t i;
    if(!c || section>=ORCH_FAMILY_COUNT) return;
    c->sections[section].expression=clamp_midi(value);
    for(i=0u;i<ORCH_MAX_PARTS;i++)
        if(c->players[i].section==section) refresh_player_expression(c,i);
}
void orch_conductor_set_section_velocity(orch_conductor_t *c,uint8_t section,uint8_t scale)
{
    if(c && section<ORCH_FAMILY_COUNT) c->sections[section].velocity_scale=clamp_midi(scale);
}
void orch_conductor_set_section_articulation(orch_conductor_t *c,uint8_t section,orch_articulation_t articulation)
{
    if(c && section<ORCH_FAMILY_COUNT && articulation<ORCH_ARTICULATION_COUNT)
        c->sections[section].articulation=(uint8_t)articulation;
}
void orch_conductor_set_section_enabled(orch_conductor_t *c,uint8_t section,uint8_t enabled)
{
    uint8_t i;
    if(!c || section>=ORCH_FAMILY_COUNT) return;
    c->sections[section].enabled=(uint8_t)(enabled!=0u);
    if(!enabled) for(i=0u;i<ORCH_MAX_PARTS;i++)
        if(c->players[i].section==section) orch_conductor_all_notes_off(c,i);
}
void orch_conductor_set_section_divisi(orch_conductor_t *c,uint8_t section,uint8_t enabled)
{
    if(c && section<ORCH_FAMILY_COUNT) {
        c->sections[section].divisi_enabled=(uint8_t)(enabled!=0u);
        c->sections[section].divisi_cursor=0u;
    }
}
void orch_conductor_set_player_enabled(orch_conductor_t *c,uint8_t part,uint8_t enabled)
{
    if(!c || part>=ORCH_MAX_PARTS) return;
    c->players[part].enabled=(uint8_t)(enabled!=0u);
    if(!enabled) orch_conductor_all_notes_off(c,part);
}
void orch_conductor_set_player_expression(orch_conductor_t *c,uint8_t part,uint8_t value)
{
    if(!c || part>=ORCH_MAX_PARTS) return;
    c->players[part].expression=clamp_midi(value);
    refresh_player_expression(c,part);
}
void orch_conductor_set_player_velocity(orch_conductor_t *c,uint8_t part,uint8_t scale)
{
    if(c && part<ORCH_MAX_PARTS) c->players[part].velocity_scale=clamp_midi(scale);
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
void orch_conductor_set_phrasing(orch_conductor_t *c,uint8_t enabled,
                                 uint8_t phrase_length_steps)
{
    uint8_t i;
    if(!c) return;
    c->phrase_enabled=(uint8_t)(enabled!=0u);
    c->phrase_length_steps=phrase_length_steps?phrase_length_steps:16u;
    c->phrase_position=0u;
    c->phrase_start=0u;
    c->phrase_end=0u;
    c->phrase_tension=0u;
    c->phrase_peak_tension=0u;
    c->phrase_harmonic_change=0u;
    c->phrase_memory_tension=0u;
    c->phrase_transition=ORCH_PHRASE_TRANSITION_REST;
    c->phrase_role=ORCH_PHRASE_OPENING;
    c->previous_phrase_role=ORCH_PHRASE_OPENING;
    for(i=0u;i<ORCH_FAMILY_COUNT;i++) c->phrase_gain[i]=127u;
    for(i=0u;i<ORCH_MAX_PARTS;i++) refresh_player_expression(c,i);
}
void orch_conductor_set_meter(orch_conductor_t *c,uint8_t steps_per_measure)
{
    if(!c) return;
    c->steps_per_measure=steps_per_measure?steps_per_measure:4u;
    c->measure_position=0u;
    c->measure_index=0u;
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
    uint8_t n,drum_hits=0u,i,pitched_count=0u;
    int drum_part;
    if(!c) return 0u;
    {
        uint8_t old_root=c->tonnetz.root_pc,old_minor=c->tonnetz.minor;
        uint8_t step=(uint8_t)(c->tonnetz.step_index%
            (c->tonnetz_config.step_count?c->tonnetz_config.step_count:1u));
        uint8_t velocity=c->tonnetz_config.steps[step].velocity;
        n=orch_tonnetz_next_step(&c->tonnetz,&c->tonnetz_config,frame,tick,
                                 step_frames,step_ticks,chord,ORCH_TONNETZ_LANES);
        if(!n) return 0u;
        update_phrase(c,old_root,old_minor,velocity);
    }
    drum_part=percussion_part(c);
    if(drum_part>=0) {
        /* Percussion is an additional section, not a mode that silences the orchestra. */
        drum_hits=schedule_drum_step(c,(uint8_t)drum_part,
            (uint8_t)((c->tonnetz.step_index-1u)&15u),frame,tick,
            step_frames,step_ticks);
        for(i=0u;i<n;i++) {
            uint8_t part=chord[i].part;
            if(part<ORCH_MAX_PARTS &&
               c->part_midi_channel[part]!=ORCH_MIDI_CHANNEL_DRUMS)
                chord[pitched_count++]=chord[i];
        }
        n=pitched_count;
        if(!n) return drum_hits;
    }
    if(c->arp_enabled) {
        orch_event_t pattern[ORCH_ARP_PATTERN_MAX_STEPS*2u];
        uint8_t generated=orch_arp_pattern_generate(&c->arp,&c->arp_config,
            chord,n,frame,tick,c->arp_steps,pattern,
            ORCH_ARP_PATTERN_MAX_STEPS*2u);
        (void)schedule_ornamented(c,pattern,generated);
    } else {
        (void)schedule_ornamented(c,chord,n);
    }
    return (uint8_t)(drum_hits+n);
}
int orch_conductor_schedule(orch_conductor_t *c,const orch_event_t *event)
{
    orch_event_t generated[ORCH_ARP_MAX_EVENTS];
    orch_arp_context_t context;
    uint8_t n;
    if(!c || !event || event->part>=ORCH_MAX_PARTS) return 0;
    if(event->type==ORCH_EVENT_NOTE_OFF) {
        orch_event_t routed;
        return route_event(c,event,&routed)?queue_insert(c,&routed):0;
    }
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
    if(!c || part>=ORCH_MAX_PARTS) return;
    if(controller==11u) {
        c->players[part].expression=clamp_midi(value);
        refresh_player_expression(c,part);
    } else if(controller==2u) orch_engine_control_change(&c->engine,part,controller,value);
}
void orch_conductor_all_notes_off(orch_conductor_t *c,uint8_t part)
{
    uint8_t i;
    if(!c) return;
    orch_engine_all_notes_off(&c->engine,part);
    for(i=0u;i<ORCH_MAX_PARTS;i++)
        if(part>=ORCH_MAX_PARTS || i==part) c->players[i].active_notes=0u;
    for(i=0u;i<ORCH_CONDUCTOR_ROUTE_CAPACITY;i++)
        if(c->note_routes[i].active &&
           (part>=ORCH_MAX_PARTS || c->note_routes[i].part==part))
            c->note_routes[i].active=0u;
}
static void apply_event(orch_conductor_t *c,const orch_event_t *event)
{
    orch_event_t e=*event;
    orch_player_state_t *player;
    orch_section_state_t *section;
    int accepted=0;
    if(e.part>=ORCH_MAX_PARTS) return;
    player=&c->players[e.part];
    section=&c->sections[player->section];
    if(e.type==ORCH_EVENT_NOTE_OFF) {
        uint8_t i;
        orch_engine_apply_event(&c->engine,&e);
        if(player->active_notes) player->active_notes--;
        for(i=0u;i<ORCH_CONDUCTOR_ROUTE_CAPACITY;i++)
            if(c->note_routes[i].active && c->note_routes[i].note_id==e.note_id)
                c->note_routes[i].active=0u;
        return;
    }
    if(!player->enabled || !section->enabled) {
        uint8_t i;
        for(i=0u;i<ORCH_CONDUCTOR_ROUTE_CAPACITY;i++)
            if(c->note_routes[i].active && c->note_routes[i].note_id==e.note_id)
                c->note_routes[i].active=0u;
        return;
    }
    e.velocity=scaled_midi(scaled_midi(clamp_midi(e.velocity),section->velocity_scale),
                           player->velocity_scale);
    if(!e.velocity) return;
    if(e.articulation==ORCH_EVENT_ARTIC_NONE &&
       section->articulation!=ORCH_ARTICULATION_NORMAL)
        e.articulation=section->articulation;
    if(c->part_midi_channel[e.part]==ORCH_MIDI_CHANNEL_DRUMS) {
        const orch_drum_map_entry_t *entry=orch_drum_map_find(e.pitch);
        const orch_instrument_preset_t *p=entry?orch_preset_get(entry->preset):0;
        if(!p) return;
        accepted=orch_engine_note_on_percussion(&c->engine,e.note_id,e.pitch,
            e.velocity,e.part,p->percussion_body,p->percussion_noise,p->percussion_brightness);
    } else accepted=orch_engine_apply_event(&c->engine,&e);
    if(accepted) {
        player->last_pitch=e.pitch;
        if(player->active_notes<255u) player->active_notes++;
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
