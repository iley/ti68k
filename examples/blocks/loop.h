#ifndef BLOCKS_LOOP_H
#define BLOCKS_LOOP_H
#include "game.h"
#include "play.h"

typedef struct {
    Game game;
    Input input;
    uint32_t last, fraction;
    uint16_t pending;
} Loop;

/* Zero-initialize, set last to ticks() and call game_init before polling. */
int advance(Loop *loop, uint32_t now, uint16_t held);
#endif
