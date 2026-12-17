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
 /* Family tables shape only the order of the existing Tonnetz chord.
    They retain note ownership and commit cursor/IDs only on full success. */
 {
  orch_arp_pattern_state_t before;
  orch_event_t high[1],generated[ORCH_ARP_PATTERN_MAX_STEPS*2u];
  static const uint8_t expected[3][4]={{60u,64u,68u,64u},
                                       {60u,68u,64u,68u},
                                       {60u,60u,68u,64u}};
  uint8_t mode,step;
  c.octave_span=0u;
  for(mode=ORCH_ARP_PATTERN_STRINGS;mode<=ORCH_ARP_PATTERN_BRASS;mode++) {
   c.mode=mode; orch_arp_pattern_init(&s);
   n=orch_arp_pattern_generate(&s,&c,chord,4u,3000u,72u,4u,out,32u);
   assert(n==8u);
   for(step=0u;step<4u;step++) {
    assert(out[step*2u].pitch==expected[mode-ORCH_ARP_PATTERN_STRINGS][step]);
    assert(out[step*2u].parent_event_id==chord[out[step*2u].pitch==60u?0u:
      (out[step*2u].pitch==64u?1u:2u)].source_event_id);
    assert(out[step*2u].note_id==out[step*2u+1u].note_id);
   }
  }
  c.mode=ORCH_ARP_PATTERN_STRINGS;
  c.octave_span=1u;
  memset(high,0,sizeof(high));
  high[0].type=ORCH_EVENT_NOTE_ON;
  high[0].pitch=120u;
  orch_arp_pattern_init(&s);
  before=s;
  assert(orch_arp_pattern_generate(&s,&c,high,1u,0u,0u,3u,
          generated,ORCH_ARP_PATTERN_MAX_STEPS*2u)==0u);
  assert(s.cursor==before.cursor && s.next_note_id==before.next_note_id &&
         s.next_event_id==before.next_event_id);
 }
 /* Octave expansion must not clamp notes to MIDI 127. Failure is atomic. */
 {
  orch_arp_pattern_state_t before;
  orch_event_t high[1],generated[ORCH_ARP_PATTERN_MAX_STEPS*2u];
  memset(high,0,sizeof(high));
  high[0].type=ORCH_EVENT_NOTE_ON;
  high[0].pitch=120u;
  high[0].note_id=77u;
  c.mode=ORCH_ARP_PATTERN_UP;
  c.octave_span=1u;
  orch_arp_pattern_init(&s);
  before=s;
  assert(orch_arp_pattern_generate(&s,&c,high,1u,0u,0u,2u,
                                   generated,ORCH_ARP_PATTERN_MAX_STEPS*2u)==0u);
  assert(s.cursor==before.cursor);
  assert(s.next_note_id==before.next_note_id);
  assert(s.next_event_id==before.next_event_id);
  assert(s.direction==before.direction);
  c.octave_span=0u;
  assert(orch_arp_pattern_generate(&s,&c,high,1u,0u,0u,1u,
                                   generated,ORCH_ARP_PATTERN_MAX_STEPS*2u)==2u);
  assert(generated[0].pitch==120u);
 }
 puts("ORCH Tonnetz ARP: ordered chord traversal, parent trace and paired note lifecycle: ok");
 return 0;
}
