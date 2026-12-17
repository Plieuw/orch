/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_transport.h"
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
 puts("ORCH transport tests passed");
 return 0;
}
