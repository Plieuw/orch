/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "orch_space_control.h"

int main(void)
{
    orch_reverb_t reverb;
    orch_reverb_config_t config;
    orch_space_control_t ui;
    uint8_t i;

    orch_reverb_config_init(&config);
    orch_reverb_init(&reverb, &config);
    orch_space_control_init(&ui, &reverb);

    assert(orch_space_control_get_focus(&ui) == ORCH_SPACE_FOCUS_ROOM);
    orch_space_control_turn(&ui, 0u, 10);
    orch_space_control_turn(&ui, 1u, -10);
    orch_space_control_turn(&ui, 2u, 20);
    orch_space_control_turn(&ui, 3u, 5);
    assert(orch_space_control_encoder_value(&ui, 0u) == 82u);
    assert(orch_space_control_encoder_value(&ui, 1u) == 66u);
    assert(orch_space_control_encoder_value(&ui, 2u) == 68u);
    assert(orch_space_control_encoder_value(&ui, 3u) == 35u);

    /* SELECT switches to four section sends; each encoder has one section. */
    orch_space_control_toggle_focus(&ui);
    assert(orch_space_control_get_focus(&ui) == ORCH_SPACE_FOCUS_SECTION_SENDS);
    for (i = 0u; i < 4u; ++i) {
        uint8_t before = orch_space_control_encoder_value(&ui, i);
        orch_space_control_turn(&ui, i, (int16_t)(i + 1u));
        assert(orch_space_control_encoder_value(&ui, i) == before + i + 1u);
    }
    assert(orch_reverb_get_parameter(&reverb, ORCH_REVERB_PARAM_ROOM) == 82u);
    orch_space_control_turn(&ui, 0u, -200);
    assert(orch_space_control_encoder_value(&ui, 0u) == 0u);
    orch_space_control_turn(&ui, 3u, 200);
    assert(orch_space_control_encoder_value(&ui, 3u) == 127u);

    /* Switching focus never resets the live reverb tail or room settings. */
    orch_space_control_toggle_focus(&ui);
    assert(orch_space_control_encoder_value(&ui, 0u) == 82u);
    puts("ORCH SPACE control: four room encoders, four section sends, bounded values: ok");
    return 0;
}
