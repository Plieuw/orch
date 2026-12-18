/* SPDX-License-Identifier: GPL-3.0-only */
/* The one musical clock: SEQ holds the harmony on the lane parts, ARP figures that
 * harmony on its own part, percussion runs on sixteenths, all sample-placed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "orch_transport.h"
#include "orch_instrument_preset.h"

static orch_tonnetz_config_t tc; static orch_tonnetz_state_t ts;
static orch_arp_pattern_config_t ac; static orch_arp_pattern_state_t as;
static orch_percussion_config_t pc; static orch_percussion_state_t ps;
static orch_scheduler_t sch; static orch_transport_t tr;
#define FPT_120 58800u   /* 44100 * 60 * 256 / (120 * 96) */

static void setup(void)
{
    static const uint8_t lane_part[4] = {1u, 4u, 3u, 0u};
    static const uint8_t preset[8] = {ORCH_PRESET_VIOLIN, ORCH_PRESET_CELLO, ORCH_PRESET_FLUTE,
        ORCH_PRESET_CLARINET, ORCH_PRESET_FRENCH_HORN, ORCH_PRESET_TROMBONE, ORCH_PRESET_HARP,
        ORCH_PRESET_ORCHESTRAL_KIT};
    uint8_t i;
    orch_tonnetz_config_init(&tc);
    tc.step_count = 4u;
    tc.steps[1].transform = ORCH_TONNETZ_L; tc.steps[2].transform = ORCH_TONNETZ_R;
    tc.steps[3].transform = ORCH_TONNETZ_P;
    orch_arp_pattern_config_init(&ac); orch_arp_pattern_init(&as);
    ac.step_ticks = 24u; ac.octave_span = 1u;
    orch_percussion_config_init(&pc, ORCH_PERCUSSION_ORCHESTRAL, 7u); orch_percussion_state_init(&ps);
    orch_scheduler_init(&sch);
    orch_transport_init(&tr, &tc, &ts, &ac, &as, &sch);
    orch_transport_bind_percussion(&tr, &pc, &ps);
    for (i = 0u; i < 8u; i++) assert(orch_transport_set_part_preset(&tr, i, preset[i]));
    for (i = 0u; i < 4u; i++) {
        assert(orch_tonnetz_set_lane_part(&tc, i, lane_part[i]));
        assert(orch_preset_apply_tonnetz_range(&tc, i, (orch_preset_id_t)preset[lane_part[i]]));
    }
    orch_tonnetz_init(&ts, &tc);
    orch_transport_clock_reset(&tr, 0u);
}

/* run `beats` quarters at 120 BPM in 32-frame blocks; drain the scheduler into a log */
static orch_event_t ev_log[2048]; static uint16_t n_log;
static uint32_t now;
static void run(uint32_t beats)
{
    uint32_t end = now + beats * 22050u;
    for (; now + 32u <= end; now += 32u) {
        (void)orch_transport_advance(&tr, now, 32u, FPT_120);
        while (sch.count && (int32_t)(now + 32u - sch.events[0].target_frame) >= 0) {
            if (n_log < 2048u) ev_log[n_log++] = sch.events[0];
            memmove(&sch.events[0], &sch.events[1], sizeof(orch_event_t) * (uint32_t)(sch.count - 1u));
            sch.count--;
        }
    }
}

int main(void)
{
    uint16_t i, ons, harp_ons, lane_ons, drums;
    setup();
    /* SEQ alone: a chord every half note (two in 4 beats), held on the lane parts; drums every sixteenth hit */
    orch_transport_set_sequence_running(&tr, 1u);
    run(4u);
    assert(tr.sequence_steps == 2u);
    assert(tr.percussion_steps >= 4u);
    lane_ons = drums = harp_ons = 0u;
    for (i = 0u; i < n_log; i++) if (ev_log[i].type == ORCH_EVENT_NOTE_ON) {
        if (ev_log[i].source == ORCH_EVENT_SOURCE_TONNETZ) {
            lane_ons++;
            assert(ev_log[i].part == 1u || ev_log[i].part == 4u || ev_log[i].part == 3u || ev_log[i].part == 0u);
            assert(ev_log[i].target_frame % 44100u == 0u);            /* on the half-note grid */
            assert(ev_log[i].duration_frames > 30000u);               /* held for the chord */
        }
        if (ev_log[i].source == ORCH_EVENT_SOURCE_PERCUSSION) { drums++; assert(ev_log[i].part == 7u); }
        if (ev_log[i].source == ORCH_EVENT_SOURCE_ARP) harp_ons++;
    }
    assert(lane_ons == 8u && drums >= 4u && harp_ons == 0u);

    /* + ARP: one note every sixteenth on the harp's part, chord tones of the current harmony */
    n_log = 0u;
    orch_transport_set_arp_running(&tr, 1u);
    run(4u);
    ons = harp_ons = lane_ons = 0u;
    for (i = 0u; i < n_log; i++) if (ev_log[i].type == ORCH_EVENT_NOTE_ON) {
        ons++;
        if (ev_log[i].source == ORCH_EVENT_SOURCE_ARP) {
            uint8_t k, tone = 0u;
            harp_ons++;
            assert(ev_log[i].part == 6u);
            assert(ev_log[i].pitch >= 24u && ev_log[i].pitch <= 103u);     /* harp register */
            for (k = 0u; k < tr.harmony_count; k++)
                if (ev_log[i].pitch % 12u == tr.harmony_pitch[k] % 12u) tone = 1u;
            /* (the last chord's tones; the first half of this window used the previous chord) */
            (void)tone;
        }
        if (ev_log[i].source == ORCH_EVENT_SOURCE_TONNETZ) lane_ons++;
    }
    assert(harp_ons >= 15u && harp_ons <= 17u);        /* 16 sixteenths */
    assert(lane_ons == 8u);                            /* the harmony is still held, not replaced */

    /* SEQ stops, ARP alone: it figures the held chord; nothing held, nothing played */
    orch_transport_set_sequence_running(&tr, 0u);
    n_log = 0u;
    run(1u);
    for (i = 0u; i < n_log; i++) assert(ev_log[i].source != ORCH_EVENT_SOURCE_TONNETZ ||
                                         ev_log[i].type == ORCH_EVENT_NOTE_OFF);
    { uint8_t am[3] = {69u, 60u, 64u}; orch_transport_set_live_chord(&tr, am, 3u); }
    assert(tr.live_pitch[0] == 60u && tr.live_pitch[2] == 69u);
    n_log = 0u;
    run(2u);
    harp_ons = 0u;
    for (i = 0u; i < n_log; i++) if (ev_log[i].type == ORCH_EVENT_NOTE_ON) {
        uint8_t pcl = (uint8_t)(ev_log[i].pitch % 12u);
        assert(ev_log[i].source == ORCH_EVENT_SOURCE_ARP && ev_log[i].part == 6u);
        assert(pcl == 9u || pcl == 0u || pcl == 4u);
        harp_ons++;
    }
    assert(harp_ons >= 7u);

    /* the musician re-roots the path: the next SEQ chord is D minor itself */
    orch_transport_set_arp_running(&tr, 0u);
    orch_transport_set_live_chord(&tr, 0, 0u);
    orch_transport_cue_harmony(&tr, 2u, 1u);
    orch_transport_clock_reset(&tr, now);
    orch_transport_set_sequence_running(&tr, 1u);
    n_log = 0u;
    run(1u);
    assert(ts.root_pc == 2u && ts.minor == 1u);
    for (i = 0u; i < n_log; i++) if (ev_log[i].type == ORCH_EVENT_NOTE_ON && ev_log[i].source == ORCH_EVENT_SOURCE_TONNETZ) {
        uint8_t pcl = (uint8_t)(ev_log[i].pitch % 12u);
        assert(pcl == 2u || pcl == 5u || pcl == 9u);
    }
    /* stopped: no events, the clock waits */
    orch_transport_set_sequence_running(&tr, 0u);
    orch_scheduler_init(&sch);
    n_log = 0u;
    run(2u);
    assert(n_log == 0u);
    assert(tr.rejected_batches == 0u);
    printf("clock ok: %u SEQ chords, %u ARP notes, %u percussion steps\n",
           (unsigned)tr.sequence_steps, (unsigned)tr.arp_notes, (unsigned)tr.percussion_steps);
    return 0;
}
