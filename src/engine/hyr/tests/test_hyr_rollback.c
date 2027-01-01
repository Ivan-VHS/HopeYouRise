#include "hyr/hyr_rollback.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    HyrInputTimeline timeline;
    HyrNetInputFrame storage[1];
    HyrNetInputFrame output;
    HyrNetInputFrame frame = {
        .tick = 10u,
        .sequence = 1u,
        .player_id = 0u,
        .buttons = 1u,
        .axis_x = 10,
        .axis_y = -10
    };

    assert(hyr_input_timeline_init(&timeline, storage, 1u) == HYR_OK);
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_OK);
    assert(timeline.count == 1u);

    /* A correction targets the existing player/tick slot, not a new slot. */
    frame.sequence = 2u;
    frame.buttons = 2u;
    frame.axis_x = -25;
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_OK);
    assert(timeline.count == 1u);
    assert(hyr_input_timeline_get(&timeline, 10u, 0u, &output) == HYR_OK);
    assert(output.sequence == 2u);
    assert(output.buttons == 2u);
    assert(output.axis_x == -25);

    /* A genuinely new tick cannot exceed caller-provided storage. */
    frame.tick = 11u;
    frame.sequence = 3u;
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_CAPACITY);
    assert(timeline.count == 1u);

    /* Replayed or stale corrections remain rejected. */
    frame.tick = 10u;
    frame.sequence = 2u;
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_STALE);

    puts("HYR rollback timeline tests: PASS");
    return 0;
}
