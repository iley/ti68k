#include "game.h"
#include "play.h"
#include <string.h>

/* Read each hex digit as a row, starting with the low nibble. */
static const uint16_t shapes[] = {
    0x070, 0x031,             /* bar, elbow */
    0x033, 0x027, 0x036,      /* square, tee, zigzag */
    0x272, 0x075, 0x711       /* cross, cup, corner */
};

static uint16_t choose(Game *g)
{
    return shapes[random_below(&g->seed, sizeof shapes / sizeof shapes[0])];
}

static int fits(const Game *g, Piece p)
{
    for (unsigned i = 0; p.mask; ++i, p.mask >>= 1) {
        if (p.mask & 1) {
            int x = p.x + (int)(i % 4);
            int y = p.y + (int)(i / 4);
            if (x < 0 || x >= BOARD_WIDTH || y < 0 || y >= BOARD_HEIGHT ||
                g->board[y][x])
                return 0;
        }
    }
    return 1;
}

static void spawn(Game *g)
{
    g->active = (Piece){(BOARD_WIDTH - 3) / 2, 0, g->next};
    g->next = choose(g);
    g->elapsed = 0;
    g->over = !fits(g, g->active);
}

void game_init(Game *g, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->seed = seed;
    g->level = 1;
    g->next = choose(g);
    spawn(g);
}

static uint16_t rotate(uint16_t mask)
{
    if (mask == 0x033)
        return mask;
    /* Rotate clockwise about the center of the 3x3 play area. */
    uint16_t result = 0;
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            if (mask & (1u << (4*y + x)))
                result |= 1u << (4*x + 2 - y);
    return result;
}

static int move(Game *g, int dx, int dy, int turn)
{
    Piece p = g->active;
    p.x += dx;
    p.y += dy;
    if (turn)
        p.mask = rotate(p.mask);
    if (!fits(g, p))
        return 0;
    g->active = p;
    return 1;
}

static void lock_piece(Game *g)
{
    Piece p = g->active;
    for (int i = 0; p.mask; ++i, p.mask >>= 1)
        if (p.mask & 1)
            g->board[p.y + i/4][p.x + i%4] = 1;

    /* Compact from the bottom so a clear never overwrites an unread row. */
    int dest = BOARD_HEIGHT;
    int empty = 1;
    for (int y = BOARD_HEIGHT - 1; y >= 0; --y) {
        uint8_t *row = g->board[y];
        int count = 0;
        for (int x = 0; x < BOARD_WIDTH; ++x)
            count += row[x];
        if (count < BOARD_WIDTH) {
            if (count)
                empty = 0;
            if (--dest != y)
                memcpy(g->board[dest], row, BOARD_WIDTH);
        }
    }
    if (dest) {
        memset(g->board, 0, dest * BOARD_WIDTH);
        g->score += (50 * dest * dest + (empty ? 500 : 0)) * g->level;
        g->rows += dest;
        g->level = g->rows >= 72 ? 10 : 1 + g->rows / 8;
    }
    spawn(g);
}

int game_step(Game *g, uint16_t actions)
{
    if (g->over) {
        if (!(actions & KEY_START))
            return 0;
        game_init(g, g->seed);
        return 1;
    }
    if (actions & KEY_PAUSE) {
        g->paused ^= 1;
        return 1;
    }
    if (g->paused)
        return 0;

    int changed = 0;
    if (actions & KEY_UP)
        changed = move(g, 0, 0, 1);
    int dx = !!(actions & KEY_RIGHT) - !!(actions & KEY_LEFT);
    if (dx)
        changed |= move(g, dx, 0, 0);

    if (actions & KEY_DROP) {
        while (move(g, 0, 1, 0))
            g->score += 2;
        lock_piece(g);
        return 1;
    }
    if (++g->elapsed >= 44 - 4*g->level || (actions & KEY_DOWN)) {
        g->elapsed = 0;
        if (!move(g, 0, 1, 0))
            lock_piece(g);
        else if (actions & KEY_DOWN)
            ++g->score;
        return 1;
    }
    return changed;
}
