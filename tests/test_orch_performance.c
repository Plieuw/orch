/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_performance.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    orch_performance_t s;
    orch_performance_init(&s);
    assert(orch_performance_expression(&s, 0u) == 32767u);
    assert(orch_performance_excitation(&s, 0u) == 32767u);
    assert(orch_performance_section_gain(&s, 0u) == 32767u);
    assert(orch_performance_mix_gain(&s, 0u) == 32767u);

    /* CC11 is post-excitation expression; CC2 remains independent. */
    assert(orch_performance_set_cc(&s, 0u, ORCH_CC_EXPRESSION, 64u));
    assert(orch_performance_expression(&s, 0u) > 16000u);
    assert(orch_performance_expression(&s, 0u) < 17000u);
    assert(orch_performance_excitation(&s, 0u) == 32767u);

    assert(orch_performance_set_cc(&s, 0u, ORCH_CC_BREATH, 32u));
    assert(orch_performance_excitation(&s, 0u) > 8000u);
    assert(orch_performance_excitation(&s, 0u) < 8500u);
    assert(orch_performance_expression(&s, 0u) > 16000u);

    assert(orch_performance_set_cc(&s, 0u, ORCH_CC_EXPRESSION, 127u));
    assert(orch_performance_set_cc(&s, 0u, ORCH_CC_BREATH, 0u));
    assert(orch_performance_expression(&s, 0u) == 32767u);
    assert(orch_performance_excitation(&s, 0u) == 0u);

    orch_performance_set_section_gain(&s, 0u, 16384u);
    assert(orch_performance_mix_gain(&s, 0u) == 16383u);
    assert(orch_performance_mix_gain(&s, 1u) == 32766u);
    assert(!orch_performance_set_cc(&s, 4u, ORCH_CC_EXPRESSION, 64u));
    assert(!orch_performance_set_cc(&s, 0u, 7u, 64u));
    assert(!orch_performance_set_cc(&s, 0u, ORCH_CC_EXPRESSION, 128u));
    orch_performance_set_expression(&s, 4u, 0u); /* ignored out-of-range part */
    puts("ORCH performance tests passed");
    return 0;
}
