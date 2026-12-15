/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ORCH_PERFORMANCE_H
#define ORCH_PERFORMANCE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define ORCH_PERFORMANCE_PARTS 4u
#define ORCH_PERFORMANCE_Q15_MAX 32767u
#define ORCH_CC_BREATH 2u
#define ORCH_CC_EXPRESSION 11u

typedef struct {
    uint16_t expression[ORCH_PERFORMANCE_PARTS];
    uint16_t excitation[ORCH_PERFORMANCE_PARTS];
    uint16_t section_gain[ORCH_PERFORMANCE_PARTS];
} orch_performance_t;

/* Neutral initialization preserves the existing engine balance and full excitation. */
void orch_performance_init(orch_performance_t *state);
/* MIDI CC values are 0..127. Only CC2 and CC11 are consumed here. */
int orch_performance_set_cc(orch_performance_t *state, uint8_t part,
                            uint8_t controller, uint8_t value);
/* Direct Q15 setters are provided for existing UI/firmware control paths. */
void orch_performance_set_expression(orch_performance_t *state, uint8_t part, uint16_t q15);
void orch_performance_set_excitation(orch_performance_t *state, uint8_t part, uint16_t q15);
void orch_performance_set_section_gain(orch_performance_t *state, uint8_t part, uint16_t q15);
uint16_t orch_performance_expression(const orch_performance_t *state, uint8_t part);
uint16_t orch_performance_excitation(const orch_performance_t *state, uint8_t part);
uint16_t orch_performance_section_gain(const orch_performance_t *state, uint8_t part);
uint16_t orch_performance_mix_gain(const orch_performance_t *state, uint8_t part);
#ifdef __cplusplus
}
#endif
#endif
