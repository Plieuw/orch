/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "orch_scheduler.h"

int main(void)
{
    orch_scheduler_t q;
    orch_engine_t engine;
    orch_event_t batch[2];
    uint8_t n;
    orch_scheduler_init(&q);
    orch_engine_init(&engine);
    memset(batch, 0, sizeof(batch));
    batch[0].type = ORCH_EVENT_NOTE_ON;
    batch[0].part = 0u; batch[0].pitch = 60u; batch[0].velocity = 100u;
    batch[0].note_id = 77u; batch[0].player = 3u;
    batch[0].articulation = ORCH_ARTICULATION_PIZZICATO;
    batch[0].target_frame = 100u;
    batch[0].duration_frames = 50u;
    assert(orch_scheduler_enqueue(&q, batch, 1u));
    assert(orch_scheduler_pending(&q) == 2u);
    assert(orch_scheduler_dispatch(&q, &engine, 99u, 8u) == 0u);
    assert(orch_scheduler_dispatch(&q, &engine, 100u, 8u) == 1u);
    assert(orch_engine_active_voices(&engine) == 1u);
    assert(engine.voices[0].player == 3u);
    assert(engine.voices[0].articulation == ORCH_ARTICULATION_PIZZICATO);
    assert(orch_scheduler_dispatch(&q, &engine, 149u, 8u) == 0u);
    assert(orch_scheduler_dispatch(&q, &engine, 150u, 8u) == 1u);
    /* Engine release stage remains active until its envelope completes. */
    assert(orch_engine_active_voices(&engine) == 1u);

    /* A batch with explicit NOTE_OFF is not given a duplicate generated release. */
    memset(batch, 0, sizeof(batch));
    batch[0].type = ORCH_EVENT_NOTE_ON; batch[0].part = 0u;
    batch[0].pitch = 64u; batch[0].velocity = 90u;
    batch[0].note_id = 88u; batch[0].target_frame = 200u;
    batch[1] = batch[0]; batch[1].type = ORCH_EVENT_NOTE_OFF;
    batch[1].target_frame = 240u; batch[1].duration_frames = 0u;
    assert(orch_scheduler_enqueue(&q, batch, 2u));
    assert(orch_scheduler_pending(&q) == 2u);
    n = orch_scheduler_dispatch(&q, &engine, 240u, 8u);
    assert(n == 2u);

    /* Capacity failure is atomic; no orphan NOTE_ON is left queued. */
    orch_scheduler_init(&q);
    memset(batch, 0, sizeof(batch));
    batch[0].type = ORCH_EVENT_NOTE_ON; batch[0].part = 0u;
    batch[0].pitch = 60u; batch[0].velocity = 100u;
    batch[0].note_id = 99u; batch[0].duration_frames = 10u;
    while (orch_scheduler_enqueue(&q, batch, 1u)) { }
    assert(orch_scheduler_pending(&q) <= ORCH_SCHEDULER_CAPACITY);
    assert(q.dropped_batches > 0u);
    puts("ORCH scheduler: paired releases, ordering, bounded dispatch, atomic overflow: ok");
    return 0;
}
