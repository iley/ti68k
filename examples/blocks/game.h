#ifndef BLOCKS_GAME_H
#define BLOCKS_GAME_H

#include <stdint.h>

#define BOARD_WIDTH 10
#define BOARD_HEIGHT 20

/* Bit (4*y + x) denotes a cell relative to the piece origin. */
typedef struct {
    int8_t x, y;
    uint16_t mask;
} Piece;

typedef struct {
    uint8_t board[BOARD_HEIGHT][BOARD_WIDTH];
    Piece active; /* Only draw while !over. */
    uint16_t next;
    uint32_t score, rows, seed;
    uint8_t level, paused, over, elapsed;
} Game;

void game_init(Game *g, uint32_t seed);
/* Supply edge/repeat actions from play.h at 50 Hz. Returns 1 on visible change. */
int game_step(Game *g, uint16_t actions);

#endif
