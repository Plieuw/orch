/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "orch_reverb.h"
#include "orch_engine.h"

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

    /* Engine integration: parts 0-1 feed the bass section bus. */
    {
        orch_engine_t engine;
        orch_reverb_config_t integrated_cfg;
        static int16_t integrated_audio[12000u * 2u];
        orch_engine_init(&engine);
        orch_reverb_config_init(&integrated_cfg);
        integrated_cfg.wet = 48u;
        integrated_cfg.send[0] = 90u;
        orch_reverb_init(&r, &integrated_cfg);
        assert(orch_engine_note_on(&engine, 77u, 48u, 112u, 0u,
                                   ORCH_FAMILY_STRINGS));
        orch_engine_render_reverb(&engine, &r, integrated_audio, 12000u);
        assert(abs_sum(integrated_audio, 24000u) > 0u);
    }

    /* SPACE-page control contract: getters/setters are bounded and independent. */
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_ROOM, 255u);
    assert(orch_reverb_get_parameter(&r, ORCH_REVERB_PARAM_ROOM) == 127u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_ROOM, 64u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_DECAY, 91u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_DAMPING, 37u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_WET, 53u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_SEND_BASS, 12u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_SEND_CELLO, 24u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_SEND_VIOLA, 36u);
    orch_reverb_set_parameter(&r, ORCH_REVERB_PARAM_SEND_VIOLIN, 48u);
    {
        orch_reverb_config_t readback;
        orch_reverb_get_config(&r, &readback);
        assert(readback.room == 64u && readback.decay == 91u);
        assert(readback.damping == 37u && readback.wet == 53u);
        assert(readback.send[0] == 12u && readback.send[1] == 24u);
        assert(readback.send[2] == 36u && readback.send[3] == 48u);
    }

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
