/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "orch_conductor.h"

int main(void)
{
    orch_conductor_t c;
    orch_arp_pattern_config_t arp;
    orch_event_t event;
    orch_conductor_status_t status;
    int16_t audio[256u*2u];
    orch_conductor_init(&c);
    assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_VIOLIN));
    assert(orch_conductor_set_part_preset(&c,1u,ORCH_PRESET_FLUTE));
    c.tonnetz_config.root_pc=0u;
    c.tonnetz_config.minor=0u;
    c.tonnetz_config.step_count=1u;
    c.tonnetz_config.steps[0].gate=80u;
    assert(orch_conductor_sequence_step(&c,0u,0u,1000u,24u)==4u);
    assert(c.queue_count==8u);
    orch_conductor_render(&c,audio,1u);
    assert(orch_engine_active_voices(&c.engine)==4u);
    assert(c.queue_count==4u);
    orch_conductor_get_status(&c,&status);
    assert(status.active_voices==4u);
    assert(status.players[0].active_voices==1u);
    assert(status.players[0].preset==ORCH_PRESET_VIOLIN);
    assert(status.players[1].family==ORCH_FAMILY_WOODWINDS);
    assert(status.players[1].active_voices==1u);

    orch_conductor_init(&c);
    orch_arp_pattern_config_init(&arp);
    arp.mode=ORCH_ARP_PATTERN_UP_DOWN;
    arp.step_frames=100u;
    arp.step_ticks=2u;
    arp.gate=90u;
    orch_conductor_set_arp(&c,1u,&arp);
    orch_conductor_set_arp_steps(&c,4u);
    assert(orch_conductor_sequence_step(&c,0u,0u,400u,8u)==4u);
    assert(c.queue_count==8u);
    orch_conductor_render(&c,audio,1u);
    assert(orch_engine_active_voices(&c.engine)==1u);
    orch_conductor_render(&c,audio,90u);
    assert(c.frame==91u);
    assert(c.queue_count==6u);

    orch_conductor_init(&c);
    orch_conductor_set_phrasing(&c,1u,8u);
    orch_conductor_set_meter(&c,4u);
    assert(c.phrase_length_steps==8u && c.phrase_enabled && c.steps_per_measure==4u);
    orch_conductor_set_sequence(&c,1u,100u,24u);
    orch_conductor_render(&c,audio,1u);
    assert(c.tonnetz.step_index==1u && orch_engine_active_voices(&c.engine)==4u);
    assert(c.phrase_position==0u && c.phrase_start && !c.phrase_end);
    assert(c.measure_position==0u && c.measure_index==0u);
    assert(c.phrase_gain[ORCH_FAMILY_STRINGS]<127u);
    orch_conductor_set_phrasing(&c,0u,8u);
    assert(c.phrase_gain[ORCH_FAMILY_STRINGS]==127u);
    orch_conductor_render(&c,audio,99u);
    assert(c.frame==100u && c.tonnetz.step_index==1u);
    orch_conductor_render(&c,audio,1u);
    assert(c.tonnetz.step_index==2u);

    orch_conductor_init(&c);
    orch_conductor_set_phrasing(&c,1u,4u);
    orch_conductor_set_meter(&c,4u);
    c.tonnetz_config.step_count=4u;
    c.tonnetz_config.steps[0].transform=ORCH_TONNETZ_HOLD;
    c.tonnetz_config.steps[1].transform=ORCH_TONNETZ_HOLD;
    c.tonnetz_config.steps[2].transform=ORCH_TONNETZ_L;
    c.tonnetz_config.steps[2].velocity=127u;
    c.tonnetz_config.steps[3].transform=ORCH_TONNETZ_HOLD;
    assert(orch_conductor_sequence_step(&c,0u,0u,100u,24u)==4u);
    assert(c.phrase_role==ORCH_PHRASE_OPENING);
    assert(orch_conductor_sequence_step(&c,100u,24u,100u,24u)==4u);
    assert(c.phrase_role==ORCH_PHRASE_CONTINUATION);
    assert(orch_conductor_sequence_step(&c,200u,48u,100u,24u)==4u);
    assert(c.phrase_role==ORCH_PHRASE_CLIMAX && c.phrase_harmonic_change);
    assert(c.phrase_peak_tension>=28u);
    assert(orch_conductor_sequence_step(&c,300u,72u,100u,24u)==4u);
    assert(c.phrase_role==ORCH_PHRASE_CLOSE && c.previous_phrase_role==ORCH_PHRASE_CLOSE);

    orch_conductor_init(&c);
    orch_conductor_set_phrasing(&c,1u,4u);
    c.tonnetz_config.step_count=8u;
    c.tonnetz_config.steps[0].transform=ORCH_TONNETZ_HOLD;
    c.tonnetz_config.steps[1].transform=ORCH_TONNETZ_HOLD;
    c.tonnetz_config.steps[2].transform=ORCH_TONNETZ_L;
    c.tonnetz_config.steps[2].velocity=127u;
    c.tonnetz_config.steps[3].transform=ORCH_TONNETZ_HOLD;
    c.tonnetz_config.steps[4].transform=ORCH_TONNETZ_P;
    c.tonnetz_config.steps[4].velocity=100u;
    assert(orch_conductor_sequence_step(&c,0u,0u,100u,24u)==4u);
    assert(c.phrase_transition==ORCH_PHRASE_TRANSITION_REST);
    assert(orch_conductor_sequence_step(&c,100u,24u,100u,24u)==4u);
    assert(orch_conductor_sequence_step(&c,200u,48u,100u,24u)==4u);
    assert(c.phrase_peak_tension>=28u);
    assert(orch_conductor_sequence_step(&c,300u,72u,100u,24u)==4u);
    assert(c.phrase_role==ORCH_PHRASE_CLOSE);
    assert(orch_conductor_sequence_step(&c,400u,96u,100u,24u)==4u);
    assert(c.phrase_start && c.phrase_role==ORCH_PHRASE_OPENING);
    assert(c.phrase_memory_tension>=28u);
    assert(c.phrase_transition==ORCH_PHRASE_TRANSITION_ANSWER);
    orch_conductor_get_status(&c,&status);
    assert(status.phrase_role==ORCH_PHRASE_OPENING);
    assert(status.phrase_transition==ORCH_PHRASE_TRANSITION_ANSWER);
    assert(status.phrase_memory_tension>=28u);
    assert(c.phrase_gain[ORCH_FAMILY_WOODWINDS]>
           c.phrase_gain[ORCH_FAMILY_CONTINUO]);

    orch_conductor_init(&c);
    memset(&event,0,sizeof(event));
    event.type=ORCH_EVENT_NOTE_ON;
    event.source=ORCH_EVENT_SOURCE_MIDI;
    event.pitch=60u;
    event.velocity=100u;
    event.part=0u;
    event.note_id=1234u;
    event.target_frame=4u;
    event.duration_frames=0u;
    assert(orch_conductor_schedule(&c,&event));
    assert(c.queue_count==1u);
    orch_conductor_control_change(&c,0u,11u,90u);
    orch_conductor_control_change(&c,0u,2u,110u);
    orch_conductor_render(&c,audio,5u);
    assert(c.frame==5u && orch_engine_active_voices(&c.engine)==1u);
    event.type=ORCH_EVENT_NOTE_OFF;
    event.target_frame=5u;
    assert(orch_conductor_schedule(&c,&event));
    orch_conductor_render(&c,audio,1u);
    assert(c.engine.voices[0].stage==ORCH_ENV_RELEASE);

    orch_conductor_init(&c);
    event.type=ORCH_EVENT_NOTE_OFF;
    event.target_frame=1000u;
    event.duration_frames=0u;
    for(uint16_t q=0u;q<ORCH_CONDUCTOR_QUEUE_CAPACITY;q++)
        assert(orch_conductor_schedule(&c,&event));
    event.type=ORCH_EVENT_NOTE_ON;
    event.note_id=999u;
    event.duration_frames=20u;
    assert(!orch_conductor_schedule(&c,&event));
    assert(c.queue_count==ORCH_CONDUCTOR_QUEUE_CAPACITY && c.dropped_events==1u);
    orch_conductor_init(&c);
    assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_VIOLIN));
    assert(orch_conductor_set_part_preset(&c,1u,ORCH_PRESET_VIOLA));
    assert(orch_conductor_set_part_preset(&c,2u,ORCH_PRESET_CELLO));
    assert(orch_conductor_set_part_preset(&c,3u,ORCH_PRESET_CONTRABASS));
    for(uint8_t p=4u;p<ORCH_MAX_PARTS;p++)
        assert(orch_conductor_set_part_preset(&c,p,ORCH_PRESET_FLUTE));
    orch_conductor_set_section_expression(&c,ORCH_FAMILY_STRINGS,96u);
    orch_conductor_set_player_expression(&c,0u,64u);
    assert(c.engine.part_expression[0]==48u);
    orch_conductor_set_section_velocity(&c,ORCH_FAMILY_STRINGS,64u);
    orch_conductor_set_player_velocity(&c,0u,64u);
    orch_conductor_set_section_articulation(&c,ORCH_FAMILY_STRINGS,ORCH_ARTICULATION_MARCATO);
    orch_conductor_set_section_divisi(&c,ORCH_FAMILY_STRINGS,1u);
    for(uint8_t p=0u;p<4u;p++) {
        memset(&event,0,sizeof(event));
        event.type=ORCH_EVENT_NOTE_ON;
        event.source=ORCH_EVENT_SOURCE_MIDI;
        event.pitch=(uint8_t)(p==0u?85u:(p==1u?70u:(p==2u?55u:35u)));
        event.velocity=100u;
        event.part=0u;
        event.note_id=(uint32_t)(2000u+p);
        event.duration_frames=20u;
        assert(orch_conductor_schedule(&c,&event));
    }
    orch_conductor_render(&c,audio,1u);
    {
        uint8_t seen=0u;
        for(uint8_t v=0u;v<ORCH_MAX_VOICES;v++) if(c.engine.voices[v].active) {
            uint8_t part=c.engine.voices[v].part;
            assert(part<4u);
            seen|=(uint8_t)(1u<<part);
            if(part==0u) assert(c.engine.voices[v].pitch==85u);
            if(part==1u) assert(c.engine.voices[v].pitch==70u);
            if(part==2u) assert(c.engine.voices[v].pitch==55u);
            if(part==3u) assert(c.engine.voices[v].pitch==35u);
            assert(c.engine.voices[v].articulation==ORCH_ARTICULATION_MARCATO);
            if(part==0u) assert(c.engine.voices[v].velocity<=26u);
            else assert(c.engine.voices[v].velocity<=51u);
        }
        assert(seen==0x0fu);
    }
    assert(c.players[0].active_notes+c.players[1].active_notes+
           c.players[2].active_notes+c.players[3].active_notes==4u);
    orch_conductor_render(&c,audio,20u);
    assert(c.players[0].active_notes+c.players[1].active_notes+
           c.players[2].active_notes+c.players[3].active_notes==0u);
    orch_conductor_set_player_enabled(&c,1u,0u);
    orch_conductor_all_notes_off(&c,1u);
    assert(c.players[1].active_notes==0u);
    orch_conductor_set_section_enabled(&c,ORCH_FAMILY_STRINGS,0u);
    memset(&event,0,sizeof(event));
    event.type=ORCH_EVENT_NOTE_ON; event.pitch=60u; event.velocity=100u;
    event.part=0u; event.note_id=3000u; event.duration_frames=10u;
    assert(!orch_conductor_schedule(&c,&event));
    assert(c.queue_count==0u);

    /* Channel-10 preset selection switches the conductor to drum-kit patterns. */
    orch_conductor_init(&c);
    assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_BASS_DRUM));
    assert(orch_conductor_get_part_midi_channel(&c,0u)==ORCH_MIDI_CHANNEL_DRUMS);
    assert(strcmp(orch_conductor_get_drum_pattern_name(ORCH_DRUM_PATTERN_ORCHESTRAL),
                  "Orchestral")==0);
    assert(strcmp(orch_conductor_get_drum_pattern_name(ORCH_DRUM_PATTERN_ROLL),
                  "Roll")==0);

    assert(orch_conductor_sequence_step(&c,0u,0u,400u,16u)==6u);
    assert(c.queue_count==12u);
    {
        uint8_t found_timpani=0u,found_bass=0u,found_cymbal=0u;
        for(uint8_t q=0u;q<c.queue_count;q++) if(c.queue[q].type==ORCH_EVENT_NOTE_ON) {
            if(c.queue[q].pitch==48u) {
                found_timpani=1u;
                assert(c.queue[q].velocity==112u);
                assert(c.queue[q].duration_frames==328u);
            } else if(c.queue[q].pitch==36u) {
                found_bass=1u;
                assert(c.queue[q].velocity==104u);
                assert(c.queue[q].duration_frames==312u);
            } else if(c.queue[q].pitch==49u) {
                found_cymbal=1u;
                assert(c.queue[q].velocity==96u);
                assert(c.queue[q].duration_frames==288u);
            }
        }
        assert(found_timpani && found_bass && found_cymbal);
    }
    orch_conductor_render(&c,audio,1u);
    assert(orch_engine_active_voices(&c.engine)==6u);
    {
        uint8_t seen36=0u,seen48=0u,seen49=0u,melodic=0u,percussion=0u;
        for(uint8_t v=0u;v<ORCH_MAX_VOICES;v++) if(c.engine.voices[v].active) {
            if(c.engine.voices[v].family==ORCH_FAMILY_PERCUSSION) percussion++;
            if(c.engine.voices[v].pitch==36u) seen36=1u;
            if(c.engine.voices[v].pitch==48u) seen48=1u;
            if(c.engine.voices[v].pitch==49u) seen49=1u;
            if(c.engine.voices[v].family!=ORCH_FAMILY_PERCUSSION) melodic++;
        }
        assert(seen36 && seen48 && seen49 && percussion==3u && melodic==3u);
    }
    orch_conductor_init(&c);
    assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_CONCERT_SNARE));
    orch_conductor_set_drum_pattern(&c,ORCH_DRUM_PATTERN_MARCH);
    orch_arp_pattern_config_init(&arp);
    arp.step_frames=100u; arp.step_ticks=4u; arp.gate=85u;
    arp.mode=ORCH_ARP_PATTERN_UP;
    orch_conductor_set_arp(&c,1u,&arp);
    orch_conductor_set_arp_steps(&c,4u);
    assert(orch_conductor_sequence_step(&c,0u,0u,400u,16u)==11u);
    assert(c.queue_count==24u);
    {
        uint8_t ons=0u,offs=0u,seen_bass=0u,seen_cymbal=0u,melodic=0u;
        uint32_t bass_frames[4]={0u,100u,200u,300u};
        uint8_t bass_vel[4]={90u,96u,104u,112u};
        for(uint8_t q=0u;q<c.queue_count;q++) {
            const orch_event_t *e=&c.queue[q];
            if(e->type==ORCH_EVENT_NOTE_ON) {
                ons++;
                if(e->part!=0u) {
                    melodic++;
                    assert(e->source==ORCH_EVENT_SOURCE_ARP);
                    continue;
                }
                assert(e->pitch==36u || e->pitch==51u);
                assert(e->source==ORCH_EVENT_SOURCE_ARP);
                assert(e->target_frame==bass_frames[(e->target_frame/100u)&3u]);
                if(e->pitch==36u) {
                    uint8_t ix=(uint8_t)(e->target_frame/100u);
                    assert(e->velocity==bass_vel[ix]);
                    assert(e->duration_frames==64u);
                    seen_bass++;
                } else {
                    assert(e->duration_frames==57u);
                    seen_cymbal++;
                }
            } else offs++;
        }
        assert(ons==12u && offs==12u && seen_bass==4u && seen_cymbal==4u && melodic==4u);
    }
    orch_conductor_init(&c);
    assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_TIMPANI));
    orch_conductor_set_drum_pattern(&c,ORCH_DRUM_PATTERN_TEXTURE);
    assert(orch_conductor_sequence_step(&c,0u,0u,400u,16u)==4u);
    assert(c.queue_count==8u && c.queue[0].pitch==76u);

    /* All channel-10 percussion patterns expose names and generate valid hits. */
    for(uint8_t pattern=0u;pattern<ORCH_DRUM_PATTERN_COUNT;pattern++) {
        orch_conductor_init(&c);
        assert(orch_conductor_set_part_preset(&c,0u,ORCH_PRESET_BASS_DRUM));
        orch_conductor_set_drum_pattern(&c,(orch_drum_pattern_t)pattern);
        assert(strlen(orch_conductor_get_drum_pattern_name((orch_drum_pattern_t)pattern))>0u);
        assert(orch_conductor_sequence_step(&c,0u,0u,400u,16u)>0u);
        assert(c.queue_count>=8u);
        {
            uint8_t drum_events=0u,melodic_events=0u;
            for(uint8_t q=0u;q<c.queue_count;q++) {
                if(c.queue[q].part==0u) drum_events++;
                else melodic_events++;
            }
            assert(drum_events>=2u && melodic_events>=6u);
        }
    }
    assert(strcmp(orch_conductor_get_drum_pattern_name((orch_drum_pattern_t)255u),"")==0);
    puts("ORCH conductor: Tonnetz, ARP, note lifecycle, MIDI scheduling, CC and sample-accurate render: ok");
    return 0;
}
