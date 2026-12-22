#include "game.h"
#include "play.h"
#include <assert.h>

static void collisions(void)
{
    Game g;
    game_init(&g, 42);
    g.active = (Piece){0, 0, 0x070};
    assert(!game_step(&g, KEY_LEFT));
    assert(game_step(&g, KEY_UP | KEY_LEFT));
    assert(g.active.mask == 0x222 && g.active.x == -1);
    assert(!game_step(&g, KEY_UP)); /* horizontal bar would cross the wall */
    assert(!game_step(&g, KEY_LEFT));
    assert(game_step(&g, KEY_RIGHT));
    g.board[1][2] = 1;
    assert(!game_step(&g, KEY_UP)); /* blocked by a tile */
    assert(g.active.mask == 0x222);
    g.active = (Piece){7, 18, 0x070};
    assert(!game_step(&g, KEY_RIGHT));
    assert(!game_step(&g, KEY_UP)); /* would cross floor */
    uint16_t preview = g.next;
    assert(game_step(&g, KEY_DOWN));
    assert(g.active.mask == preview);
    assert(g.board[19][7] && g.board[19][8] && g.board[19][9]);
    assert(!g.score);
}

static void clears(void)
{
    for (int extra = 0; extra <= 1; ++extra) {
        Game g;
        game_init(&g, 123);
        g.rows = 7;
        for (int y = 18; y < 20; ++y)
            for (int x = 0; x < 8; ++x)
                g.board[y][x] = 1;
        g.board[17][0] = extra;
        g.active = (Piece){8, 0, 0x033};
        game_step(&g, KEY_DOWN);
        assert(g.score == 1 && g.active.y == 1);
        game_step(&g, KEY_DROP);
        assert(g.rows == 9 && g.level == 2);
        assert(g.score == 1 + 34 + 200 + (extra ? 0 : 500));
        for (int y = 0; y < BOARD_HEIGHT; ++y)
            for (int x = 0; x < BOARD_WIDTH; ++x)
                assert(g.board[y][x] == (extra && y == 19 && x == 0));
        for (int i = 0; i < 35; ++i)
            assert(!game_step(&g, 0));
        assert(game_step(&g, 0));
        assert(g.active.y == 1);
    }
}

static void lifecycle(void)
{
    Game g;
    game_init(&g, 0);
    for (int i = 0; i < 39; ++i)
        assert(!game_step(&g, 0));
    assert(game_step(&g, KEY_PAUSE) && g.paused);
    for (int i = 0; i < 500; ++i)
        assert(!game_step(&g, KEY_LEFT | KEY_DROP | KEY_START));
    assert(game_step(&g, KEY_PAUSE) && !g.paused);
    assert(!g.score && !g.active.y);
    assert(game_step(&g, 0) && g.active.y == 1);

    g.active = (Piece){0, 0, 0x033};
    g.next = 0x272;
    g.board[1][4] = 1;
    assert(game_step(&g, KEY_DROP) && g.over);
    assert(!game_step(&g, KEY_DROP | KEY_PAUSE));
    assert(game_step(&g, KEY_START));
    assert(!g.over && !g.paused && !g.score && !g.rows && g.level == 1);
    assert(!g.board[1][4] && !g.board[19][0]);
}

int main(void)
{
    collisions();
    clears();
    lifecycle();
    return 0;
}
