/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_percussion.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
 orch_percussion_config_t c;
 orch_percussion_state_t s,before;
 orch_event_t events[ORCH_PERCUSSION_MAX_EVENTS];
 uint8_t n,i,ons=0u,offs=0u;
 orch_percussion_config_init(&c,ORCH_PERCUSSION_MARCH,3u);
 orch_percussion_state_init(&s);
 c.subdivisions=4u;
 n=orch_percussion_generate_step(&s,&c,0u,1000u,96u,960u,96u,
                                 events,ORCH_PERCUSSION_MAX_EVENTS);
 assert(n==16u && s.generated_steps==1u);
 for(i=0u;i<n;i++) {
  assert(events[i].midi_channel==10u && events[i].part==3u);
  assert(events[i].pitch==36u || events[i].pitch==42u);
  assert(events[i].source==ORCH_EVENT_SOURCE_PERCUSSION);
  if(events[i].type==ORCH_EVENT_NOTE_ON) ++ons;
  else ++offs;
 }
 assert(ons==8u && offs==8u);
 for(i=0u;i<n;i+=2u) {
  assert(events[i].type==ORCH_EVENT_NOTE_ON);
  assert(events[i+1u].type==ORCH_EVENT_NOTE_OFF);
  assert(events[i].note_id==events[i+1u].note_id);
  assert(events[i+1u].target_frame>=events[i].target_frame);
 }
 orch_percussion_state_init(&s); before=s;
 assert(orch_percussion_generate_step(&s,&c,0u,0u,0u,960u,96u,
                                      events,1u)==0u);
 assert(memcmp(&s,&before,sizeof(s))==0);
 orch_percussion_config_init(&c,ORCH_PERCUSSION_TIMPANI,2u);
 n=orch_percussion_generate_step(&s,&c,0u,0u,0u,960u,96u,
                                 events,ORCH_PERCUSSION_MAX_EVENTS);
 assert(n==2u && events[0].pitch==47u);
 assert(orch_percussion_set_hit(&c,15u,2u,49u,77u,8u));
 assert(c.hits[15][2].pitch==49u && c.hits[15][2].velocity==77u);
 assert(c.hits[15][2].offset==8u);
 assert(!orch_percussion_set_hit(&c,16u,0u,49u,77u,0u));
 assert(!orch_percussion_set_hit(&c,0u,3u,49u,77u,0u));
 assert(!orch_percussion_set_hit(&c,0u,0u,128u,77u,0u));
 orch_percussion_clear_hit(&c,15u,2u);
 assert(c.hits[15][2].pitch==0u);
 assert(orch_percussion_toggle_hit(&c,7u,1u));
 assert(c.hits[7][1].pitch==50u && c.hits[7][1].velocity==78u);
 assert(orch_percussion_toggle_hit(&c,7u,1u));
 assert(c.hits[7][1].pitch==0u);
 assert(!orch_percussion_toggle_hit(&c,16u,0u));

 /* Conductor shapes table velocity, not pitch, offset or note lifecycle. */
 orch_percussion_config_init(&c,ORCH_PERCUSSION_MARCH,3u);
 orch_percussion_state_init(&s);
 {
  orch_conductor_cue_t cue;
  memset(&cue,0,sizeof(cue)); cue.dynamics=64u;
  n=orch_percussion_generate_step_cued(&s,&c,0u,100u,24u,960u,96u,
                                       &cue,events,ORCH_PERCUSSION_MAX_EVENTS);
  assert(n==4u);
  assert(events[0].pitch==36u && events[0].velocity==52u);
  assert(events[2].pitch==42u && events[2].velocity==39u);
  assert(events[0].target_frame==100u && events[0].musical_tick==24u);
  assert(events[1].type==ORCH_EVENT_NOTE_OFF &&
         events[1].note_id==events[0].note_id);
  cue.downbeat=1u;
  orch_percussion_state_init(&s);
  n=orch_percussion_generate_step_cued(&s,&c,0u,100u,24u,960u,96u,
                                       &cue,events,ORCH_PERCUSSION_MAX_EVENTS);
  assert(n==4u && events[0].velocity==56u);
  assert(events[2].velocity==39u);
 }
 puts("ORCH percussion tests passed");
 return 0;
}
