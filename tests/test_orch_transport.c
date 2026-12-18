/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_transport.h"
#include "orch_instrument_preset.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void make_chord(orch_event_t chord[3]) {
 uint8_t i; memset(chord,0,sizeof(orch_event_t)*3u);
 for(i=0u;i<3u;i++) {
  chord[i].type=ORCH_EVENT_NOTE_ON; chord[i].source=ORCH_EVENT_SOURCE_MIDI;
  chord[i].pitch=(uint8_t)(60u+i*4u); chord[i].velocity=96u;
  chord[i].part=i; chord[i].note_id=(uint32_t)(100u+i);
  chord[i].source_event_id=(uint32_t)(200u+i); chord[i].duration_frames=500u;
 }
}
int main(void) {
 orch_tonnetz_config_t tc; orch_tonnetz_state_t ts,before;
 orch_arp_pattern_config_t ac; orch_arp_pattern_state_t as;
 orch_percussion_config_t pc; orch_percussion_state_t ps,ps_before;
 orch_scheduler_t scheduler; orch_transport_t transport;
 orch_event_t input[3]; uint8_t i,drum_events,melodic_events;
 orch_tonnetz_config_init(&tc); orch_tonnetz_init(&ts,&tc);
 orch_arp_pattern_config_init(&ac); orch_arp_pattern_init(&as);
 orch_percussion_config_init(&pc,ORCH_PERCUSSION_ORCHESTRAL,7u);
 orch_percussion_state_init(&ps);
 orch_scheduler_init(&scheduler);
 orch_transport_init(&transport,&tc,&ts,&ac,&as,&scheduler);
 orch_transport_set_sequence_running(&transport,1u);
 assert(orch_transport_sequence_step(&transport,0u,0u,1000u,96u));
 assert(transport.sequence_steps==1u&&orch_scheduler_pending(&scheduler)==8u);
 orch_scheduler_init(&scheduler);
 orch_transport_set_arp_running(&transport,1u);
 orch_transport_set_arp_steps_per_chord(&transport,4u);
 before=ts;
 assert(orch_transport_sequence_step(&transport,1000u,96u,1000u,96u));
 assert(transport.sequence_steps==2u&&transport.arp_chords==1u);
 assert(orch_scheduler_pending(&scheduler)==8u);
 assert(ts.step_index==(uint8_t)(before.step_index+1u));

 /* One shared SEQ step now schedules melody and drum hits as one batch. */
 orch_scheduler_init(&scheduler);
 pc.subdivisions=2u;
 orch_transport_bind_percussion(&transport,&pc,&ps);
 { orch_conductor_cue_t cue; memset(&cue,0,sizeof(cue)); cue.dynamics=64u;
   orch_transport_set_conductor_cue(&transport,&cue); }
 assert(orch_transport_sequence_step(&transport,2000u,192u,1000u,96u));
 assert(transport.percussion_steps==1u);
 assert(orch_scheduler_pending(&scheduler)==12u);
 drum_events=0u; melodic_events=0u;
 for(i=0u;i<scheduler.count;i++) {
  if(scheduler.events[i].source==ORCH_EVENT_SOURCE_ARP &&
     scheduler.events[i].type==ORCH_EVENT_NOTE_ON) {
   assert(scheduler.events[i].velocity==50u);
   ++melodic_events;
  }
  if(scheduler.events[i].source==ORCH_EVENT_SOURCE_PERCUSSION) {
   assert(scheduler.events[i].midi_channel==10u);
   assert(scheduler.events[i].pitch==42u);
   assert(scheduler.events[i].velocity==39u);
   assert(scheduler.events[i].part==7u);
   ++drum_events;
  }
 }
 assert(drum_events==4u);
 assert(melodic_events==4u);

 orch_transport_set_sequence_running(&transport,0u);
 make_chord(input);
 assert(orch_transport_submit_chord(&transport,input,3u,3000u,288u));
 assert(orch_scheduler_pending(&scheduler)==20u);
 orch_scheduler_init(&scheduler);
 orch_transport_set_arp_running(&transport,0u);
 assert(orch_transport_submit_chord(&transport,input,3u,4000u,384u));
 assert(orch_scheduler_pending(&scheduler)==6u);

 /* Null cue restores literal table velocity behavior. */
 orch_transport_set_conductor_cue(&transport,0);
 /* Full queue rejects the combined batch and restores every generator cursor. */
 orch_scheduler_init(&scheduler);
 pc.hits[3][0].pitch=36u; pc.hits[3][0].velocity=90u;
 scheduler.count=ORCH_SCHEDULER_CAPACITY;
 orch_transport_set_sequence_running(&transport,1u);
 before=ts; ps_before=ps;
 assert(!orch_transport_sequence_step(&transport,5000u,480u,1000u,96u));
 assert(ts.step_index==before.step_index);
 assert(memcmp(&ps,&ps_before,sizeof(ps))==0);
 assert(transport.rejected_batches!=0u);
 /* Per-part preset phrasing is applied by the shared transport, not left
  * as an optional adapter-side helper. The conductor chooses one of four
  * phrase cells; sequence and ARP retain their separate articulation gates. */
 orch_tonnetz_config_init(&tc); orch_tonnetz_init(&ts,&tc);
 orch_arp_pattern_config_init(&ac); orch_arp_pattern_init(&as);
 orch_scheduler_init(&scheduler);
 orch_transport_init(&transport,&tc,&ts,&ac,&as,&scheduler);
 orch_transport_set_sequence_running(&transport,1u);
 assert(orch_transport_set_part_preset(&transport,0u,ORCH_PRESET_VIOLIN));
 assert(!orch_transport_set_part_preset(&transport,8u,ORCH_PRESET_VIOLIN));
 assert(!orch_transport_set_part_preset(&transport,0u,255u));
 { orch_conductor_cue_t cue; memset(&cue,0,sizeof(cue));
   cue.dynamics=127u; cue.phrase_phase=0u;
   orch_transport_set_conductor_cue(&transport,&cue); }
 assert(orch_transport_sequence_step(&transport,10000u,960u,1000u,96u));
 { uint8_t found=0u;
   for(i=0u;i<scheduler.count;i++) if(scheduler.events[i].type==ORCH_EVENT_NOTE_ON &&
      scheduler.events[i].part==0u) {
    assert(scheduler.events[i].velocity==104u);
    assert(scheduler.events[i].duration_frames==768u);
    found=1u; break;
   }
   assert(found);
 }

 /* ARP profile gate updates the paired NOTE_OFF deadline by note ID. */
 orch_tonnetz_init(&ts,&tc); orch_arp_pattern_init(&as);
 orch_scheduler_init(&scheduler);
 orch_transport_set_arp_running(&transport,1u);
 orch_transport_set_arp_steps_per_chord(&transport,4u);
 assert(orch_transport_sequence_step(&transport,20000u,1056u,1000u,96u));
 { uint8_t found=0u; uint32_t note_id=0u,off_frame=0u,on_frame=0u,duration=0u;
   for(i=0u;i<scheduler.count;i++) {
    orch_event_t *ev=&scheduler.events[i];
    if(ev->type==ORCH_EVENT_NOTE_ON && ev->source==ORCH_EVENT_SOURCE_ARP &&
       ev->part==0u) {
     note_id=ev->note_id; on_frame=ev->target_frame; duration=ev->duration_frames;
     assert(ev->duration_frames==4364u);
     assert(ev->velocity==100u); found=1u; break;
    }
   }
   assert(found);
   found=0u;
   for(i=0u;i<scheduler.count;i++) if(scheduler.events[i].type==ORCH_EVENT_NOTE_OFF &&
      scheduler.events[i].note_id==note_id) {
     off_frame=scheduler.events[i].target_frame; found=1u; break;
   }
   assert(found && off_frame==on_frame+duration);
 }
 /* The preset's four-cell ARP order and octave lift now shape real
  * chord-tone selection. The third violin ARP cell lifts the selected tone
  * only while it remains inside the preset register; NOTE_OFF mirrors pitch. */
 orch_scheduler_init(&scheduler);
 orch_arp_pattern_init(&as);
 orch_arp_pattern_config_init(&ac);
 ac.octave_span=0u;
 make_chord(input);
 input[0].part=0u; input[1].part=0u; input[2].part=0u;
 input[0].pitch=60u; input[1].pitch=64u; input[2].pitch=67u;
 input[0].source_event_id=301u; input[1].source_event_id=302u;
 input[2].source_event_id=303u;
 orch_transport_set_arp_running(&transport,0u);
 orch_transport_set_arp_running(&transport,1u);
 assert(orch_transport_submit_chord(&transport,input,3u,30000u,2000u));
 { static const uint8_t expected[4]={60u,64u,79u,64u};
   uint8_t step=0u;
   for(i=0u;i<scheduler.count;i++) {
    orch_event_t *ev=&scheduler.events[i];
    if(ev->type==ORCH_EVENT_NOTE_ON&&ev->source==ORCH_EVENT_SOURCE_ARP) {
     uint8_t j,paired=0u;
     assert(step<4u && ev->pitch==expected[step]);
     for(j=0u;j<scheduler.count;j++)
      if(scheduler.events[j].type==ORCH_EVENT_NOTE_OFF&&
         scheduler.events[j].note_id==ev->note_id) {
       assert(scheduler.events[j].pitch==ev->pitch);
       paired=1u; break;
      }
     assert(paired); step++;
    }
   }
   assert(step==4u);
 }

 /* The shared transport must pass the live cue into Tonnetz voice-leading,
  * not merely apply dynamics after the chord has already been selected. */
 {
  orch_conductor_cue_t cue;
  orch_event_t *first;
  orch_tonnetz_config_init(&tc);
  tc.root_pc=0u; tc.minor=0u; tc.lane_mask=0x01u;
  assert(orch_tonnetz_set_lane_range(&tc,0u,60u,64u,62u));
  assert(orch_tonnetz_set_lane_role(&tc,0u,ORCH_ROLE_UPPER_MELODY));
  orch_tonnetz_init(&ts,&tc);
  orch_scheduler_init(&scheduler);
  orch_transport_init(&transport,&tc,&ts,&ac,&as,&scheduler);
  orch_transport_set_sequence_running(&transport,1u);
  memset(&cue,0,sizeof(cue)); cue.dynamics=127u; cue.downbeat=1u;
  orch_transport_set_conductor_cue(&transport,&cue);
  assert(orch_transport_sequence_step(&transport,0u,0u,100u,24u));
  assert(orch_scheduler_pending(&scheduler)==2u); /* NOTE_ON + generated NOTE_OFF */
  first=&scheduler.events[0];
  assert(first->type==ORCH_EVENT_NOTE_ON && first->pitch==60u);
  orch_tonnetz_init(&ts,&tc);
  orch_scheduler_init(&scheduler);
  cue.downbeat=0u; cue.phrase_phase=64u;
  orch_transport_set_conductor_cue(&transport,&cue);
  assert(orch_transport_sequence_step(&transport,100u,24u,100u,24u));
  assert(orch_scheduler_pending(&scheduler)==2u); /* NOTE_ON + generated NOTE_OFF */
  first=&scheduler.events[0];
  assert(first->type==ORCH_EVENT_NOTE_ON && first->pitch==64u);
 }
 /* Brass preset accents are applied by the shared transport only on a
  * conductor downbeat, after dynamics and phrase shaping. */
 {
  orch_conductor_cue_t cue;
  uint8_t plain_velocity=0u, accented_velocity=0u, plain_pitch=0u, accented_pitch=0u;
  uint8_t pass;
  for(pass=0u;pass<2u;pass++) {
   orch_tonnetz_config_init(&tc);
   tc.root_pc=0u; tc.minor=0u; tc.lane_mask=0x01u;
   tc.steps[0].velocity=40u;
   assert(orch_tonnetz_set_lane_range(&tc,0u,60u,84u,72u));
   assert(orch_tonnetz_set_lane_role(&tc,0u,ORCH_ROLE_UPPER_MELODY));
   orch_tonnetz_init(&ts,&tc);
   orch_arp_pattern_config_init(&ac); orch_arp_pattern_init(&as);
   orch_scheduler_init(&scheduler);
   orch_transport_init(&transport,&tc,&ts,&ac,&as,&scheduler);
   orch_transport_set_sequence_running(&transport,1u);
   assert(orch_transport_set_part_preset(&transport,0u,ORCH_PRESET_TRUMPET));
   memset(&cue,0,sizeof(cue)); cue.dynamics=127u;
   cue.phrase_phase=64u; cue.downbeat=(uint8_t)(pass!=0u);
   orch_transport_set_conductor_cue(&transport,&cue);
   assert(orch_transport_sequence_step(&transport,0u,0u,100u,24u));
   for(i=0u;i<scheduler.count;i++) if(scheduler.events[i].type==ORCH_EVENT_NOTE_ON) {
    if(pass) { accented_velocity=scheduler.events[i].velocity; accented_pitch=scheduler.events[i].pitch; }
    else { plain_velocity=scheduler.events[i].velocity; plain_pitch=scheduler.events[i].pitch; }
    break;
   }
  }
  assert(plain_velocity!=0u && accented_velocity>plain_velocity);
  assert(plain_pitch==accented_pitch);
 }
 puts("ORCH transport tests passed");
 return 0;
}
