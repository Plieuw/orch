/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "orch_arp_pattern.h"

int main(void)
{
 orch_arp_pattern_state_t s;
 orch_arp_pattern_config_t c;
 orch_event_t chord[4],out[ORCH_ARP_PATTERN_MAX_STEPS*2u];
 uint8_t i,n;
 memset(chord,0,sizeof(chord));
 for(i=0u;i<4u;i++) {
  chord[i].type=ORCH_EVENT_NOTE_ON;
  chord[i].source=ORCH_EVENT_SOURCE_TONNETZ;
  chord[i].pitch=(uint8_t)(60u+i*4u);
  chord[i].velocity=100u;
  chord[i].part=i;
  chord[i].source_event_id=0x10000000u+i;
 }
 orch_arp_pattern_config_init(&c);
 orch_arp_pattern_init(&s);
 n=orch_arp_pattern_generate(&s,&c,chord,4u,1000u,0u,4u,out,32u);
 assert(n==8u);
 for(i=0u;i<4u;i++) {
  assert(out[i*2u].type==ORCH_EVENT_NOTE_ON);
  assert(out[i*2u+1u].type==ORCH_EVENT_NOTE_OFF);
  assert(out[i*2u].pitch==chord[i].pitch);
  assert(out[i*2u].source==ORCH_EVENT_SOURCE_ARP);
  assert(out[i*2u].parent_event_id==chord[i].source_event_id);
  assert(out[i*2u].note_id==out[i*2u+1u].note_id);
  assert(out[i*2u].source_event_id==out[i*2u+1u].source_event_id);
 }
 c.mode=ORCH_ARP_PATTERN_DOWN;
 orch_arp_pattern_init(&s);
 n=orch_arp_pattern_generate(&s,&c,chord,4u,2000u,48u,4u,out,32u);
 assert(n==8u);
 assert(out[0].pitch==72u && out[2].pitch==68u &&
        out[4].pitch==64u && out[6].pitch==60u);
 chord[0].articulation=ORCH_EVENT_ARTIC_MARCATO;
 c.mode=ORCH_ARP_PATTERN_UP_DOWN; c.octave_span=1u;
 orch_arp_pattern_init(&s);
 n=orch_arp_pattern_generate(&s,&c,chord,4u,3000u,96u,8u,out,32u);
 assert(n==16u);
 assert(out[0].pitch==60u && out[6].pitch==72u && out[8].pitch==68u);
 assert(out[0].articulation==ORCH_EVENT_ARTIC_MARCATO);
 c.mode=ORCH_ARP_PATTERN_ROTATE; c.octave_span=1u;
 orch_arp_pattern_init(&s);
 n=orch_arp_pattern_generate(&s,&c,chord,4u,4000u,192u,8u,out,32u);
 assert(n==16u);
 assert(out[0].pitch==60u && out[2].pitch==64u && out[4].pitch==68u && out[6].pitch==72u);
 assert(out[8].pitch==76u && out[14].pitch==72u);
 /* Every named traversal is bounded, produces paired notes and preserves source ownership. */
 for(uint8_t mode=0u;mode<ORCH_ARP_PATTERN_MODE_COUNT;mode++) {
  c.mode=mode;
  orch_arp_pattern_init(&s);
  assert(strlen(orch_arp_pattern_mode_name((orch_arp_pattern_mode_t)mode))>0u);
  n=orch_arp_pattern_generate(&s,&c,chord,4u,5000u,240u,8u,out,32u);
  assert(n==16u);
  for(i=0u;i<8u;i++) {
   assert(out[i*2u].type==ORCH_EVENT_NOTE_ON);
   assert(out[i*2u+1u].type==ORCH_EVENT_NOTE_OFF);
   assert(out[i*2u].note_id==out[i*2u+1u].note_id);
   assert(out[i*2u].pitch<=127u);
  }
 }
 assert(strcmp(orch_arp_pattern_mode_name((orch_arp_pattern_mode_t)255u),"")==0);
 puts("ORCH Tonnetz ARP: traversal, rotating phrase, octave motion, parent trace and paired note lifecycle: ok");
 return 0;
}
