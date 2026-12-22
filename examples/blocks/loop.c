#include "loop.h"

int advance(Loop *loop, uint32_t now, uint16_t held)
{
    uint32_t delta = elapsed_ticks(now, loop->last);
    loop->last = now;
    /* Preserve brief taps between steps. Don't simulate an entire sleep
       or debugger stop. Paused and finished rounds only need input. */
    loop->pending |= held & ~loop->input.held;
    if (delta > TICKS_PER_SECOND)
        delta = TICKS_PER_SECOND;
    loop->fraction += delta * 50;
    int changed = 0;
    while (loop->fraction >= TICKS_PER_SECOND) {
        loop->fraction -= TICKS_PER_SECOND;
        input_step(&loop->input, held | loop->pending,
                   KEY_LEFT | KEY_RIGHT | KEY_DOWN, 10, 3);
        loop->pending = 0;
        int stopped = loop->game.paused || loop->game.over;
        changed |= game_step(&loop->game, loop->input.pressed | loop->input.repeated);
        if (stopped || loop->game.paused || loop->game.over) {
            loop->fraction = 0;
            break;
        }
    }
    return changed;
}
