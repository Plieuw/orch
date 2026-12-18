/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "orch_tonnetz.h"
int main(void)
{
    orch_tonnetz_config_t c;
    orch_tonnetz_state_t s;
    orch_event_t e[ORCH_TONNETZ_LANES];
    uint8_t n,i,d,t,m;
    orch_tonnetz_config_init(&c);
    assert(c.lane_role[0] == ORCH_ROLE_LOW_FOUNDATION);
    assert(c.lane_role[1] == ORCH_ROLE_COUNTERLINE);
    assert(c.lane_role[2] == ORCH_ROLE_INNER_HARMONY);
    assert(c.lane_role[3] == ORCH_ROLE_UPPER_MELODY);
    assert(orch_tonnetz_set_lane_role(&c,1u,ORCH_ROLE_BRASS_SUPPORT));
    assert(!orch_tonnetz_set_lane_role(&c,4u,ORCH_ROLE_BRASS_SUPPORT));
    assert(!orch_tonnetz_set_lane_role(&c,0u,(orch_part_role_t)99));
    assert(orch_tonnetz_set_lane_role(&c,1u,ORCH_ROLE_COUNTERLINE));
    assert(c.lane_part[0]==0u && c.lane_part[3]==3u);
    assert(orch_tonnetz_set_lane_part(&c,0u,6u));
    assert(orch_tonnetz_set_lane_part(&c,1u,6u));
    assert(!orch_tonnetz_set_lane_part(&c,4u,0u));
    assert(!orch_tonnetz_set_lane_part(&c,2u,8u));
    assert(orch_tonnetz_set_lane_range(&c,0u,30u,52u,42u));
    assert(!orch_tonnetz_set_lane_range(&c,0u,60u,50u,55u));
    assert(!orch_tonnetz_set_lane_range(&c,4u,30u,52u,42u));
    /* Restore the canonical bass range for the progression tests. */
    assert(orch_tonnetz_set_lane_range(&c,0u,28u,55u,43u));
    c.root_pc=0u; c.minor=0u; c.step_count=3u;
    c.steps[0].transform=ORCH_TONNETZ_HOLD;
    c.steps[1].transform=ORCH_TONNETZ_L;
    c.steps[2].transform=ORCH_TONNETZ_R;
    for(i=0u;i<3u;i++) { c.steps[i].velocity=100u; c.steps[i].gate=80u; }
    orch_tonnetz_init(&s,&c);
    /* Insufficient capacity must not emit a partial chord or advance state. */
    {
        orch_tonnetz_state_t before;
        orch_tonnetz_init(&before,&c);
        assert(orch_tonnetz_next_step(&before,&c,1000u,0u,1000u,24u,e,3u)==0u);
        assert(before.step_index==0u && before.root_pc==c.root_pc);
        assert(before.has_voicing==0u);
    }
    /* An impossible register/chord intersection rejects the whole step atomically. */
    {
        orch_tonnetz_config_t impossible;
        orch_tonnetz_state_t state, before;
        orch_tonnetz_config_init(&impossible);
        impossible.root_pc=0u;
        assert(orch_tonnetz_set_lane_range(&impossible,3u,56u,56u,56u));
        orch_tonnetz_init(&state,&impossible);
        before=state;
        assert(orch_tonnetz_next_step(&state,&impossible,0u,0u,100u,24u,
                                      e,ORCH_TONNETZ_LANES)==0u);
        assert(state.step_index==before.step_index);
        assert(state.root_pc==before.root_pc && state.minor==before.minor);
        assert(state.next_note_id==before.next_note_id);
        assert(state.next_event_id==before.next_event_id);
        assert(state.has_voicing==0u);
    }
    n=orch_tonnetz_next_step(&s,&c,1000u,0u,1000u,24u,e,ORCH_TONNETZ_LANES);
    assert(n==4u && s.root_pc==0u && s.minor==0u);
    for(i=0u;i<n;i++) {
        assert(e[i].type==ORCH_EVENT_NOTE_ON);
        assert(e[i].source==ORCH_EVENT_SOURCE_TONNETZ);
        assert(e[i].duration_frames==800u && e[i].duration_ticks==19u);
        assert(e[i].note_id>=0x4000u && e[i].note_id<0x8000u);
        assert(e[i].source_event_id>=0x10000000u);
        if(i) assert((uint8_t)(e[i].pitch-e[i-1u].pitch)>=3u);
        if(i==0u) assert(e[i].pitch>=28u && e[i].pitch<=55u);
        if(i==1u) assert(e[i].pitch>=36u && e[i].pitch<=67u);
        if(i==2u) assert(e[i].pitch>=48u && e[i].pitch<=76u);
        if(i==3u) assert(e[i].pitch>=55u && e[i].pitch<=88u);
    }
    n=orch_tonnetz_next_step(&s,&c,2000u,24u,1000u,24u,e,ORCH_TONNETZ_LANES);
    assert(n==4u && s.root_pc==4u && s.minor==1u);
    orch_tonnetz_get_metrics(&s,&d,&t,&m);
    assert(d==4u && t==72u);
    n=orch_tonnetz_next_step(&s,&c,3000u,48u,1000u,24u,e,ORCH_TONNETZ_LANES);
    assert(n==4u && s.root_pc==7u && s.minor==0u);
    /* HOLD preserves a stable voicing; no needless octave/register jumps. */
    {
        uint8_t prior[ORCH_TONNETZ_LANES];
        for(i=0u;i<ORCH_TONNETZ_LANES;i++) prior[i]=e[i].pitch;
        c.steps[0].transform=ORCH_TONNETZ_HOLD;
        s.step_index=0u;
        n=orch_tonnetz_next_step(&s,&c,3500u,60u,1000u,24u,e,ORCH_TONNETZ_LANES);
        assert(n==4u);
        for(i=0u;i<4u;i++) assert(e[i].pitch==prior[i]);
    }
    /* Every chromatic tonic and both chord qualities must remain in instrument ranges. */
    {
        uint8_t root, quality, lane;
        for(root=0u;root<12u;root++) for(quality=0u;quality<2u;quality++) {
            orch_tonnetz_config_t sweep;
            orch_tonnetz_state_t state;
            orch_event_t notes[ORCH_TONNETZ_LANES];
            orch_tonnetz_config_init(&sweep);
            sweep.root_pc=root; sweep.minor=quality;
            orch_tonnetz_init(&state,&sweep);
            assert(orch_tonnetz_next_step(&state,&sweep,0u,0u,100u,24u,
                                           notes,ORCH_TONNETZ_LANES)==4u);
            for(lane=0u;lane<4u;lane++) {
                static const uint8_t lo[4]={28u,36u,48u,55u};
                static const uint8_t hi[4]={55u,67u,76u,88u};
                assert(notes[lane].pitch>=lo[lane] && notes[lane].pitch<=hi[lane]);
                if(lane) assert(notes[lane].pitch>=notes[lane-1u].pitch+3u);
            }
        }
    }
    /* Shared chord tones win over a small role-preference advantage. */
    {
        orch_tonnetz_config_t common;
        orch_tonnetz_state_t common_state;
        orch_event_t common_events[ORCH_TONNETZ_LANES];
        orch_tonnetz_config_init(&common);
        common.root_pc=0u;
        common.minor=0u;
        common.step_count=2u;
        common.lane_mask=0x01u;
        common.steps[1].transform=ORCH_TONNETZ_R; /* C major -> A minor */
        assert(orch_tonnetz_set_lane_range(&common,0u,48u,76u,60u));
        assert(orch_tonnetz_set_lane_role(&common,0u,ORCH_ROLE_LOW_FOUNDATION));
        orch_tonnetz_init(&common_state,&common);
        assert(orch_tonnetz_next_step(&common_state,&common,0u,0u,100u,24u,
                                      common_events,ORCH_TONNETZ_LANES)==1u);
        assert(common_events[0].pitch==60u); /* C */
        assert(orch_tonnetz_next_step(&common_state,&common,100u,24u,100u,24u,
                                      common_events,ORCH_TONNETZ_LANES)==1u);
        assert(common_events[0].pitch==60u); /* C is shared by both chords */
    }
    /* A lane returning after silence starts from its own register centre. */
    {
        orch_tonnetz_config_t sparse;
        orch_tonnetz_state_t sparse_state;
        orch_event_t sparse_events[ORCH_TONNETZ_LANES];
        orch_tonnetz_config_init(&sparse);
        sparse.root_pc=0u;
        sparse.minor=0u;
        sparse.lane_mask=0x01u;
        orch_tonnetz_init(&sparse_state,&sparse);
        assert(orch_tonnetz_next_step(&sparse_state,&sparse,0u,0u,100u,24u,
                                      sparse_events,ORCH_TONNETZ_LANES)==1u);
        assert(sparse_state.voiced_lane_mask==0x01u);
        sparse.lane_mask=0x02u;
        assert(orch_tonnetz_next_step(&sparse_state,&sparse,100u,24u,100u,24u,
                                      sparse_events,ORCH_TONNETZ_LANES)==1u);
        assert(sparse_events[0].part==1u);
        assert(sparse_events[0].pitch==52u);
        assert(sparse_state.voiced_lane_mask==0x03u);
    }
    /* A step table can thin the ensemble independently of the global mask. */
    {
        orch_tonnetz_state_t table_state, before;
        orch_tonnetz_config_t table_config;
        orch_event_t table_events[ORCH_TONNETZ_LANES];
        orch_tonnetz_config_init(&table_config);
        table_config.step_count=2u;
        table_config.steps[0].lane_mask=0x05u;
        orch_tonnetz_init(&table_state,&table_config);
        n=orch_tonnetz_next_step(&table_state,&table_config,0u,0u,100u,24u,
                                 table_events,ORCH_TONNETZ_LANES);
        assert(n==2u);
        assert(table_events[0].part==0u && table_events[1].part==2u);
        assert(table_state.step_index==1u);
        table_config.steps[1].lane_mask=0u;
        before=table_state;
        assert(orch_tonnetz_next_step(&table_state,&table_config,100u,24u,100u,24u,
                                      table_events,ORCH_TONNETZ_LANES)==0u);
        assert(table_state.step_index==before.step_index);
        assert(table_state.next_note_id==before.next_note_id);
    }
    c.lane_mask=0x05u;
    n=orch_tonnetz_next_step(&s,&c,4000u,72u,1000u,24u,e,ORCH_TONNETZ_LANES);
    assert(n==2u);
    assert(e[0].part==6u && e[1].part==2u);
    c.lane_mask=0x03u; c.lane_part[0]=5u; c.lane_part[1]=5u;
    orch_tonnetz_init(&s,&c);
    n=orch_tonnetz_next_step(&s,&c,5000u,96u,1000u,24u,e,ORCH_TONNETZ_LANES);
    assert(n==2u && e[0].part==5u && e[1].part==5u);

    /* The conductor colours close chord-tone choices without defeating
       common-tone movement or changing the Tonnetz harmony. */
    {
        orch_tonnetz_config_t colour;
        orch_tonnetz_state_t down_state, phrase_state;
        orch_conductor_cue_t down = {0}, phrase = {0};
        orch_event_t down_event[ORCH_TONNETZ_LANES];
        orch_event_t phrase_event[ORCH_TONNETZ_LANES];
        orch_tonnetz_config_init(&colour);
        colour.root_pc=0u; colour.minor=0u; colour.lane_mask=0x01u;
        assert(orch_tonnetz_set_lane_range(&colour,0u,60u,64u,62u));
        assert(orch_tonnetz_set_lane_role(&colour,0u,ORCH_ROLE_UPPER_MELODY));
        orch_tonnetz_init(&down_state,&colour);
        orch_tonnetz_init(&phrase_state,&colour);
        down.downbeat=1u; down.phrase_phase=0u;
        phrase.downbeat=0u; phrase.phrase_phase=64u;
        assert(orch_tonnetz_next_step_cued(&down_state,&colour,&down,
            0u,0u,100u,24u,down_event,ORCH_TONNETZ_LANES)==1u);
        assert(orch_tonnetz_next_step_cued(&phrase_state,&colour,&phrase,
            0u,0u,100u,24u,phrase_event,ORCH_TONNETZ_LANES)==1u);
        assert(down_event[0].pitch==60u); /* downbeat: root */
        assert(phrase_event[0].pitch==64u); /* phrase centre: third */
        assert(down_state.root_pc==phrase_state.root_pc);
        assert(down_event[0].note_id==phrase_event[0].note_id);
        /* A one-semitone movement to a shared tone still beats all cue colour. */
        colour.step_count=2u;
        colour.steps[1].transform=ORCH_TONNETZ_R;
        assert(orch_tonnetz_set_lane_role(&colour,0u,ORCH_ROLE_LOW_FOUNDATION));
        down.downbeat=0u; down.phrase_phase=64u;
        orch_tonnetz_init(&down_state,&colour);
        assert(orch_tonnetz_next_step_cued(&down_state,&colour,&down,
            0u,0u,100u,24u,down_event,ORCH_TONNETZ_LANES)==1u);
        assert(orch_tonnetz_next_step_cued(&down_state,&colour,&down,
            100u,24u,100u,24u,down_event,ORCH_TONNETZ_LANES)==1u);
        assert(down_event[0].pitch==60u); /* shared C remains anchored */
    }
    puts("ORCH Tonnetz: P/L/R harmony, deterministic voicing, explicit lane routing, metrics: ok");
    return 0;
}
