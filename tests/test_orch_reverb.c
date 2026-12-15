/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "orch_reverb.h"

static uint32_t abs_sum(const int16_t *x, uint32_t n)
{
    uint32_t i, total = 0u;
    for (i = 0u; i < n; ++i)
        total += (uint32_t)(x[i] < 0 ? -(int32_t)x[i] : x[i]);
    return total;
}

int main(void)
{
    static int16_t left[6000], right[6000];
    int16_t sl[ORCH_REVERB_SECTIONS] = {0, 0, 0, 0};
    int16_t sr[ORCH_REVERB_SECTIONS] = {0, 0, 0, 0};
    int16_t ol, or_;
    orch_reverb_t r;
    orch_reverb_config_t c;
    uint32_t i, peak = 0u;

    assert(sizeof(r) <= ORCH_REVERB_BUDGET_BYTES);
    orch_reverb_config_init(&c);
    orch_reverb_init(&r, &c);

    /* A section send excites the shared room; the tail remains after input stops. */
    sl[0] = 24000;
    sr[0] = 24000;
    orch_reverb_process_frame(&r, sl, sr, &ol, &or_);
    assert(ol == 0 && or_ == 0); /* delay network has not returned yet */
    sl[0] = 0;
    sr[0] = 0;
    for (i = 0u; i < 6000u; ++i) {
        orch_reverb_process_frame(&r, sl, sr, &left[i], &right[i]);
        if ((uint32_t)(left[i] < 0 ? -(int32_t)left[i] : left[i]) > peak)
            peak = (uint32_t)(left[i] < 0 ? -(int32_t)left[i] : left[i]);
    }
    assert(abs_sum(left, 6000u) > 0u);
    assert(abs_sum(right, 6000u) > 0u);
    assert(peak <= 32767u);

    /* Zero wet is a deterministic mute; clear removes the stored tail. */
    c.wet = 0u;
    orch_reverb_set_config(&r, &c);
    orch_reverb_clear(&r);
    for (i = 0u; i < 32u; ++i) {
        orch_reverb_process_frame(&r, sl, sr, &ol, &or_);
        assert(ol == 0 && or_ == 0);
    }

    /* Per-section sends are independent. */
    c.wet = 127u;
    c.send[0] = 0u;
    c.send[1] = 127u;
    c.send[2] = 0u;
    c.send[3] = 0u;
    orch_reverb_set_config(&r, &c);
    orch_reverb_clear(&r);
    sl[0] = 24000;
    sr[0] = 24000;
    for (i = 0u; i < 3000u; ++i)
        orch_reverb_process_frame(&r, sl, sr, &ol, &or_);
    assert(abs_sum(&ol, 1u) == 0u);
    sl[0] = 0;
    sr[0] = 0;
    sl[1] = 24000;
    sr[1] = 24000;
    for (i = 0u; i < 3000u; ++i) {
        orch_reverb_process_frame(&r, sl, sr, &ol, &or_);
        if (ol || or_) break;
    }
    assert(i < 3000u);

    puts("ORCH reverb: stereo shared room, four sends, bounded state, tail and clear: ok");
    return 0;
}
