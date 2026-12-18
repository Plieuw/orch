/* SPDX-License-Identifier: GPL-3.0-only */
/* Measured dynamic layers: the same note played softly is darker than played hard (brass, reeds, strings),
 * and CC2 (breath / bow) moves a sounding note between the layers. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "orch_instrument_preset.h"

/* brightness: RMS of the first difference over RMS (rises with upper harmonics) */
static double brightness(orch_engine_t *e)
{
    static int16_t b[2 * 256];
    double s = 0.0, d = 0.0;
    int i, k, prev = 0;
    for (k = 0; k < 40; k++) orch_engine_render(e, b, 256u);         /* past the attack */
    for (k = 0; k < 8; k++) {
        orch_engine_render(e, b, 256u);
        for (i = 0; i < 256; i++) {
            int x = b[2 * i];
            s += (double)x * x; d += (double)(x - prev) * (x - prev); prev = x;
        }
    }
    return sqrt(d / (s + 1.0));
}

int main(void)
{
    static const orch_preset_id_t inst[] = {ORCH_PRESET_TRUMPET, ORCH_PRESET_FRENCH_HORN, ORCH_PRESET_OBOE,
                                            ORCH_PRESET_CLARINET, ORCH_PRESET_VIOLIN, ORCH_PRESET_FLUTE};
    unsigned i;
    orch_engine_t e;
    for (i = 0; i < sizeof inst / sizeof inst[0]; i++) {
        const orch_instrument_preset_t *p = orch_preset_get(inst[i]);
        double soft, loud;
        orch_engine_init(&e);
        assert(orch_preset_note_on(&e, 1u, (uint8_t)(p->range_center - 6u), 30u, 0u, inst[i]));
        assert(e.voices[0].wave_table_soft != 0 && e.voices[0].dyn_mix < 40u);
        soft = brightness(&e);
        orch_engine_init(&e);
        assert(orch_preset_note_on(&e, 2u, (uint8_t)(p->range_center - 6u), 127u, 0u, inst[i]));
        loud = brightness(&e);
        printf("%-12s soft %.3f loud %.3f\n", p->name, soft, loud);
        fflush(stdout);
        /* (the flute's breath noise dominates this measure; its layers differ less) */
        assert(loud > soft * (inst[i] == ORCH_PRESET_FLUTE ? 1.0 : 1.08));
    }
    /* CC2 moves a sounding note's colour */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 3u, 70u, 110u, 0u, ORCH_PRESET_TRUMPET));
    {
        uint8_t before = e.voices[0].dyn_mix;
        orch_engine_control_change(&e, 0u, 2u, 20u);
        assert(e.voices[0].dyn_mix < before);
    }
    /* percussion and pizzicato have one layer */
    orch_engine_init(&e);
    assert(orch_preset_note_on(&e, 4u, 60u, 100u, 0u, ORCH_PRESET_PIZZICATO_STRINGS));
    assert(e.voices[0].wave_table_soft == 0);
    printf("dynamics ok\n");
    return 0;
}
