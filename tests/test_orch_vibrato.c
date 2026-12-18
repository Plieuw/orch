/* SPDX-License-Identifier: GPL-3.0-only */
/* Performance layer: delayed family vibrato, CC1 depth, none where players use none. */
#include <assert.h>
#include <stdio.h>
#include "orch_instrument_preset.h"

static void run(orch_engine_t *e, uint32_t frames, uint32_t *lo, uint32_t *hi)
{
    static int16_t buf[64];
    uint32_t done;
    for (done = 0u; done < frames; done += 32u) {
        orch_engine_render(e, buf, 32u);
        if (e->voices[0].phase_inc < *lo) *lo = e->voices[0].phase_inc;
        if (e->voices[0].phase_inc > *hi) *hi = e->voices[0].phase_inc;
    }
}

int main(void)
{
    orch_engine_t e;
    uint32_t lo, hi, base;
    /* violin: steady for the first ~200 ms, then a vibrato of about +-16 cents */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 1u, 69u, 100u, 0u, ORCH_PRESET_VIOLIN));
    base = e.voices[0].base_inc; lo = hi = base;
    run(&e, 8000u, &lo, &hi);
    assert(lo == base && hi == base);
    run(&e, 44100u, &lo, &hi);
    assert(hi > base && lo < base);
    assert((hi - base) > base / 1000u && (hi - base) < base / 50u);   /* ~1 % = 17 cents */
    /* clarinet: straight tone; CC1 adds vibrato at once */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 2u, 69u, 100u, 0u, ORCH_PRESET_CLARINET));
    base = e.voices[0].base_inc; lo = hi = base;
    run(&e, 44100u, &lo, &hi);
    assert(lo == base && hi == base);
    orch_engine_control_change(&e, 0u, 1u, 127u);
    assert(orch_engine_get_part_control(&e, 0u, 1u) == 127u);
    run(&e, 22050u, &lo, &hi);
    assert(hi > base && lo < base);
    /* pizzicato and percussion: none */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 3u, 60u, 100u, 0u, ORCH_PRESET_PIZZICATO_STRINGS));
    base = e.voices[0].base_inc; lo = hi = base;
    run(&e, 22050u, &lo, &hi);
    assert(lo == base && hi == base);
    printf("vibrato ok\n");
    return 0;
}
