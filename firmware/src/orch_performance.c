/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_performance.h"

static uint16_t clamp_q15(uint16_t value)
{
    return value > ORCH_PERFORMANCE_Q15_MAX ? ORCH_PERFORMANCE_Q15_MAX : value;
}

static uint16_t midi_to_q15(uint8_t value)
{
    return (uint16_t)(((uint32_t)value * ORCH_PERFORMANCE_Q15_MAX + 63u) / 127u);
}

void orch_performance_init(orch_performance_t *s)
{
    uint8_t i;
    if (!s) return;
    for (i = 0u; i < ORCH_PERFORMANCE_PARTS; ++i) {
        s->expression[i] = ORCH_PERFORMANCE_Q15_MAX;
        s->excitation[i] = ORCH_PERFORMANCE_Q15_MAX;
        s->section_gain[i] = ORCH_PERFORMANCE_Q15_MAX;
    }
}

int orch_performance_set_cc(orch_performance_t *s, uint8_t part,
                            uint8_t controller, uint8_t value)
{
    if (!s || part >= ORCH_PERFORMANCE_PARTS || value > 127u) return 0;
    if (controller == ORCH_CC_BREATH) {
        s->excitation[part] = midi_to_q15(value);
        return 1;
    }
    if (controller == ORCH_CC_EXPRESSION) {
        s->expression[part] = midi_to_q15(value);
        return 1;
    }
    return 0;
}

void orch_performance_set_expression(orch_performance_t *s, uint8_t p, uint16_t v)
{
    if (s && p < ORCH_PERFORMANCE_PARTS) s->expression[p] = clamp_q15(v);
}
void orch_performance_set_excitation(orch_performance_t *s, uint8_t p, uint16_t v)
{
    if (s && p < ORCH_PERFORMANCE_PARTS) s->excitation[p] = clamp_q15(v);
}
void orch_performance_set_section_gain(orch_performance_t *s, uint8_t p, uint16_t v)
{
    if (s && p < ORCH_PERFORMANCE_PARTS) s->section_gain[p] = clamp_q15(v);
}
uint16_t orch_performance_expression(const orch_performance_t *s, uint8_t p)
{
    return (s && p < ORCH_PERFORMANCE_PARTS) ? s->expression[p] : 0u;
}
uint16_t orch_performance_excitation(const orch_performance_t *s, uint8_t p)
{
    return (s && p < ORCH_PERFORMANCE_PARTS) ? s->excitation[p] : 0u;
}
uint16_t orch_performance_section_gain(const orch_performance_t *s, uint8_t p)
{
    return (s && p < ORCH_PERFORMANCE_PARTS) ? s->section_gain[p] : 0u;
}
uint16_t orch_performance_mix_gain(const orch_performance_t *s, uint8_t p)
{
    uint32_t v;
    if (!s || p >= ORCH_PERFORMANCE_PARTS) return 0u;
    if (s->expression[p] == ORCH_PERFORMANCE_Q15_MAX &&
        s->section_gain[p] == ORCH_PERFORMANCE_Q15_MAX)
        return ORCH_PERFORMANCE_Q15_MAX;
    v = (uint32_t)s->expression[p] * s->section_gain[p];
    return (uint16_t)((v + 16383u) >> 15);
}
