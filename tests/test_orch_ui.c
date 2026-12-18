/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_ui.h"
#include <assert.h>
#include <stdio.h>
static unsigned draw_calls, led_writes;
static uint8_t last_leds[ORCH_UI_LED_COUNT];
static void test_fill(void *ctx,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color)
{ (void)ctx; (void)color; assert(x<240u && y<124u && w<=240u-x && h<=124u-y); ++draw_calls; }
static void test_line(void *ctx,uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t color)
{ (void)ctx; (void)color; assert(x1<240u && x2<240u && y1<124u && y2<124u); ++draw_calls; }
static void test_text(void *ctx,uint16_t x,uint16_t y,const char *s,uint16_t color)
{ (void)ctx; (void)color; assert(x<240u && y<124u && s); ++draw_calls; }
static void test_leds(void *ctx,const uint8_t *values,uint8_t count)
{
    uint8_t i;
    (void)ctx;
    assert(values && count==ORCH_UI_LED_COUNT);
    for(i=0u;i<count;i++) {
        assert(values[i]<=127u);
        last_leds[i]=values[i];
    }
    ++led_writes;
}
int main(void)
{
    orch_engine_t engine; orch_performance_t performance;
    orch_tonnetz_config_t tonnetz; orch_tonnetz_state_t tonnetz_state;
    orch_arp_pattern_config_t arp_pattern; orch_arp_pattern_state_t arp_state;
    orch_arp_config_t ornaments; orch_reverb_t reverb; orch_reverb_config_t room_cfg;
    orch_space_control_t space; orch_scheduler_t scheduler; orch_transport_t transport;
    orch_percussion_config_t percussion; orch_percussion_state_t percussion_state;
    orch_ui_t ui; orch_ui_snapshot_t snap;
    orch_ui_display_t display={0,test_fill,test_line,test_text};
    orch_ui_output_t output={{0,test_fill,test_line,test_text},0,test_leds};
    uint8_t page,seq_running=1u,arp_running=0u; orch_adsr_t before;
    uint8_t led_test[ORCH_UI_LED_COUNT];

    orch_engine_init(&engine); orch_performance_init(&performance);
    orch_tonnetz_config_init(&tonnetz); orch_tonnetz_init(&tonnetz_state,&tonnetz);
    orch_arp_pattern_config_init(&arp_pattern); orch_arp_pattern_init(&arp_state);
    orch_arp_config_init(&ornaments); orch_reverb_config_init(&room_cfg);
    orch_reverb_init(&reverb,&room_cfg); orch_space_control_init(&space,&reverb);
    orch_scheduler_init(&scheduler);
    orch_transport_init(&transport,&tonnetz,&tonnetz_state,&arp_pattern,&arp_state,&scheduler);
    orch_percussion_config_init(&percussion,ORCH_PERCUSSION_ORCHESTRAL,7u);
    orch_percussion_state_init(&percussion_state);
    orch_ui_init(&ui,&engine,&performance,&tonnetz,&tonnetz_state,&arp_pattern,
                 &ornaments,&space,&seq_running,&arp_running);
    orch_ui_bind_transport(&ui,&transport);
    orch_ui_bind_percussion(&ui,&percussion,&percussion_state);

    uint8_t leds[ORCH_UI_LED_COUNT];
    assert(orch_ui_read(&ui,&snap));
    assert(snap.page==ORCH_UI_HOME && snap.sequence_running==1u);
    assert(snap.arp_running==0u && snap.active_voices==0u);
    orch_ui_build_led_frame(&snap,leds);
    assert(leds[0]==127u && leds[1]==28u);
    assert(orch_ui_adjust_encoder(&ui,0u,1)); assert(ui.selected_part==1u);
    /* Preset changes clear only the routed lane's old-instrument anchor. */
    tonnetz_state.previous_pitch[1]=80u;
    tonnetz_state.voiced_lane_mask=0x02u;
    tonnetz_state.has_voicing=1u;
    tonnetz_state.previous_pitch[0]=42u;
    tonnetz_state.voiced_lane_mask|=0x01u;
    assert(orch_ui_adjust_encoder(&ui,1u,1));
    assert(ui.preset[1]==ORCH_PRESET_VIOLA);
    assert((tonnetz_state.voiced_lane_mask&0x02u)==0u);
    assert(tonnetz_state.previous_pitch[1]==0u);
    assert((tonnetz_state.voiced_lane_mask&0x01u)!=0u);
    assert(tonnetz_state.previous_pitch[0]==42u && tonnetz_state.has_voicing);
    assert(orch_engine_get_part_family(&engine,1u)==ORCH_FAMILY_STRINGS);
    /* A preset request during a sounding note is visible and applied only
       after the release tail has fully ended. */
    {
        int16_t audio[512u*2u];
        uint16_t block;
        assert(orch_preset_note_on(&engine,9001u,60u,100u,1u,ORCH_PRESET_VIOLA));
        assert(orch_ui_adjust_encoder(&ui,1u,1));
        assert(ui.preset[1]==ORCH_PRESET_VIOLA);
        assert((ui.pending_preset_mask&(uint8_t)(1u<<1u))!=0u);
        assert(orch_ui_read(&ui,&snap));
        assert(snap.preset_pending && snap.pending_preset==ORCH_PRESET_CELLO);
        assert(orch_ui_service_pending_presets(&ui)==0u);
        orch_engine_note_off(&engine,9001u);
        for(block=0u;block<100u;block++) orch_engine_render(&engine,audio,512u);
        assert(orch_ui_present(&ui,&output));
        assert(ui.preset[1]==ORCH_PRESET_CELLO);
        assert((ui.pending_preset_mask&(uint8_t)(1u<<1u))==0u);
        assert(orch_ui_read(&ui,&snap) && !snap.preset_pending);
        assert(tonnetz.lane_low[1]==orch_preset_get(ORCH_PRESET_CELLO)->range_low);
    }

    assert(orch_ui_set_page(&ui,ORCH_UI_PART));
    assert(orch_ui_adjust_encoder(&ui,1u,1)); assert(performance.part_section[1]==1u);
    assert(orch_ui_adjust_encoder(&ui,2u,-2)); assert(tonnetz.lane_low[0]<tonnetz.lane_high[0]);
    ui.selected_lane=1u;
    assert(orch_ui_adjust_encoder(&ui,3u,2));
    assert(tonnetz.lane_high[1]>tonnetz.lane_low[1]);
    assert(orch_ui_read(&ui,&snap) && snap.selected_lane==1u);
    assert(snap.selected_lane_part==1u);
    tonnetz.lane_part[1]=6u;
    assert(orch_ui_read(&ui,&snap) && snap.selected_lane_part==6u);
    tonnetz.lane_part[1]=1u;
    ui.selected_lane=0u;

    assert(orch_ui_set_page(&ui,ORCH_UI_ENVELOPE));
    assert(orch_engine_get_part_adsr(&engine,1u,&before));
    assert(orch_ui_adjust_encoder(&ui,0u,5));
    assert(orch_engine_get_part_adsr(&engine,1u,&snap.adsr));
    assert(snap.adsr.attack_ms==before.attack_ms+5u);

    assert(orch_ui_set_page(&ui,ORCH_UI_PERFORMANCE));
    assert(orch_ui_adjust_encoder(&ui,0u,-7));
    assert(performance.conductor.section_expression[1]==120u);
    assert(orch_ui_read(&ui,&snap) && snap.section_expression==120u);
    /* The next conductor tick propagates the edited section target to every
       member part; the UI no longer writes a CC11 value that gets overwritten. */
    {
        orch_conductor_cue_t cue;
        orch_performance_update(&performance,&engine,0u,&cue);
        assert(orch_engine_get_part_control(&engine,1u,11u)==cue.expression[1]);
        assert(orch_ui_read(&ui,&snap));
        assert(snap.conductor_downbeat==1u && snap.conductor_beat_pulse==1u);
        assert(snap.conductor_phrase_phase==cue.phrase_phase);
        assert(snap.conductor_dynamics==cue.dynamics);
        assert(snap.conductor_timbre==cue.timbre);
        orch_ui_build_led_frame(&snap,leds);
        assert(leds[8]==cue.timbre);
    }
    assert(orch_ui_adjust_encoder(&ui,1u,4));
    assert(orch_engine_get_part_control(&engine,1u,2u)==100u);

    assert(orch_ui_set_page(&ui,ORCH_UI_SEQUENCE));
    assert(orch_ui_adjust_encoder(&ui,0u,2));
    assert(tonnetz.root_pc==2u && tonnetz_state.root_pc==2u);
    assert(orch_ui_adjust_encoder(&ui,1u,1));
    assert(tonnetz.steps[0].transform==ORCH_TONNETZ_P);
    assert(orch_ui_adjust_encoder(&ui,2u,-5));
    assert(tonnetz.steps[0].velocity==95u);
    assert(orch_ui_adjust_encoder(&ui,3u,5));
    assert(tonnetz.steps[0].gate==85u);
    assert(orch_ui_toggle_step_lane(&ui));
    assert((tonnetz.steps[0].lane_mask&0x01u)==0u);
    assert(orch_ui_read(&ui,&snap) && (snap.step_lane_mask&0x01u)==0u);
    assert(transport.sequence_running==1u && transport.arp_running==0u);

    assert(orch_ui_set_page(&ui,ORCH_UI_ARP));
    assert(orch_ui_adjust_encoder(&ui,0u,1));
    assert(arp_pattern.mode==ORCH_ARP_PATTERN_DOWN);
    assert(orch_ui_adjust_encoder(&ui,0u,3));
    assert(arp_pattern.mode==ORCH_ARP_PATTERN_STRINGS);
    assert(orch_ui_read(&ui,&snap));
    assert(orch_ui_adjust_encoder(&ui,1u,1));
    assert(arp_pattern.step_ticks==24u && arp_pattern.step_frames==11025u);
    assert(orch_ui_adjust_encoder(&ui,2u,2));
    assert(arp_pattern.octave_span==2u);
    assert(orch_ui_adjust_encoder(&ui,3u,-10));
    assert(arp_pattern.gate==80u);
    assert(transport.sequence_running==1u && transport.arp_running==0u);

    /* PLAY and ARP controls update separate transport flags. */
    orch_ui_toggle_sequence(&ui);
    assert(transport.sequence_running==0u && transport.arp_running==0u);
    arp_state.cursor=7u;
    orch_ui_toggle_arp(&ui);
    assert(transport.sequence_running==0u && transport.arp_running==1u);
    assert(arp_state.cursor==0u);
    orch_ui_set_sequence_running(&ui,1u);
    assert(transport.sequence_running==1u && transport.arp_running==1u);
    orch_ui_set_arp_running(&ui,0u);
    assert(transport.sequence_running==1u && transport.arp_running==0u);
    assert(orch_ui_read(&ui,&snap) && snap.sequence_running==1u && snap.arp_running==0u);

    assert(orch_ui_set_page(&ui,ORCH_UI_PERCUSSION));
    assert(orch_ui_read(&ui,&snap) && snap.percussion_preset==ORCH_PERCUSSION_ORCHESTRAL);
    assert(snap.percussion_part==7u && snap.percussion_step_hits==1u);
    assert(orch_ui_adjust_encoder(&ui,0u,1));
    assert(percussion.preset==ORCH_PERCUSSION_MARCH);
    assert(orch_ui_adjust_encoder(&ui,1u,1));
    assert(percussion.subdivisions==2u);
    assert(orch_ui_adjust_encoder(&ui,2u,-10));
    assert(percussion.gate==62u);
    assert(orch_ui_adjust_encoder(&ui,3u,12));
    assert(percussion.swing==12u);
    assert(transport.percussion_config==&percussion);
    orch_ui_select_percussion_step(&ui,5u);
    assert(orch_ui_set_percussion_hit(&ui,2u,46u,88u,4u));
    assert(percussion.hits[5][2].pitch==46u);
    assert(orch_ui_read(&ui,&snap));
    assert(snap.percussion_selected_step==5u && snap.percussion_step_hits==1u);
    orch_ui_build_led_frame(&snap,leds);
    assert(leds[5]==127u);
    assert((snap.percussion_active_steps&(uint16_t)(1u<<5u))!=0u);
    orch_ui_clear_percussion_hit(&ui,2u);
    assert(percussion.hits[5][2].pitch==0u);
    assert(orch_ui_read(&ui,&snap) && snap.percussion_step_hits==0u);
    assert(orch_ui_set_percussion_hit(&ui,0u,36u,90u,0u));
    assert(orch_ui_set_percussion_hit(&ui,1u,38u,90u,0u));
    assert(orch_ui_read(&ui,&snap) && snap.percussion_step_hits==2u);
    orch_ui_build_led_frame(&snap,leds);
    assert(leds[5]==127u);
    orch_ui_clear_percussion_hit(&ui,0u);
    orch_ui_clear_percussion_hit(&ui,1u);
    assert(orch_ui_read(&ui,&snap) && snap.percussion_step_hits==0u);
    assert(orch_ui_toggle_percussion_hit(&ui,0u));
    assert(percussion.hits[5][0].pitch==36u);
    assert(orch_ui_toggle_percussion_hit(&ui,0u));
    assert(percussion.hits[5][0].pitch==0u);
    assert(orch_ui_set_page(&ui,ORCH_UI_SPACE));
    assert(orch_ui_adjust_encoder(&ui,1u,3));
    assert(orch_reverb_get_parameter(&reverb,ORCH_REVERB_PARAM_DECAY)==room_cfg.decay+3u);
    orch_ui_toggle_space_focus(&ui);
    assert(orch_ui_adjust_encoder(&ui,1u,2));
    assert(orch_reverb_get_parameter(&reverb,ORCH_REVERB_PARAM_SEND_CELLO)==room_cfg.send[1]+2u);
    for(page=0u;page<ORCH_UI_PAGE_COUNT;page++) {
        assert(orch_ui_set_page(&ui,(orch_ui_page_t)page));
        assert(orch_ui_read(&ui,&snap)); orch_ui_render(&snap,&display);
        assert(orch_ui_present(&ui,&output));
    }
    assert(draw_calls>100u && led_writes==(uint8_t)(ORCH_UI_PAGE_COUNT+1u));
    assert(last_leds[ui.selected_percussion_step]==127u);
    snap.page=ORCH_UI_HOME;
    snap.selected_part=6u;
    snap.active_voices=8u;
    snap.voice_steals=2u;
    orch_ui_build_led_frame(&snap,led_test);
    assert(led_test[6]==127u && led_test[0]==28u);
    assert(led_test[8]==63u && led_test[9]==15u);
    assert(!orch_ui_set_page(&ui,(orch_ui_page_t)8));
    assert(orch_ui_read(&ui,&snap) && snap.page==ORCH_UI_PERCUSSION);
    puts("ORCH UI model tests passed");
    return 0;
}
