#include <ti68k.h>
#include <string.h>
#include "loop.h"

static Frame frame;
static Loop loop;

static void piece(int x, int y, uint16_t mask)
{
    for (int i = 0; mask; ++i, mask >>= 1) {
        if (mask & 1) {
            int px = x + 6 * (i % 4), py = y + 6 * (i / 4);
            draw_rect(frame, px, py, 5, 5, 1);
            fill_rect(frame, px + 2, py + 2, 1, 1, 1);
        }
    }
}

static void render(const Game *g)
{
    memset(frame, 0, sizeof frame);
    draw_rect(frame, 89, 3, 62, 122, 1);
    for (int y = 0; y < BOARD_HEIGHT; ++y)
        for (int x = 0; x < BOARD_WIDTH; ++x)
            if (g->board[y][x])
                fill_rect(frame, 90 + 6*x, 4 + 6*y, 5, 5, 1);
    if (!g->over)
        piece(90 + 6*g->active.x, 4 + 6*g->active.y, g->active.mask);

    frame_text(frame, 7, 7, "SCORE");
    frame_number(frame, 7, 19, g->score);
    fill_rect(frame, 7, 32, 73, 1, 1);
    frame_text(frame, 7, 40, "ROWS");
    frame_number(frame, 7, 52, g->rows);
    frame_text(frame, 50, 40, "LEVEL");
    frame_number(frame, 50, 52, g->level);
    draw_rect(frame, 7, 69, 73, 34, 1);
    frame_text(frame, 14, 82, "NEXT");
    piece(51, 77, g->next);
    frame_text(frame, 7, 114, g->over ? "GAME OVER" : g->paused ? "PAUSED" : "IN PLAY");

    /* A small stepped skyline next to the wordmark. */
    for (int x = 0; x < 5; ++x) {
        int h = 4 * (x < 3 ? x + 1 : 5 - x);
        fill_rect(frame, 160 + 5*x, 17 - h, 4, h, 1);
    }
    frame_text(frame, 193, 9, "CAIRN");
    fill_rect(frame, 160, 23, 74, 1, 1);
    frame_text(frame, 160, 31, "< >   MOVE");
    frame_text(frame, 160, 44, "UP    ROTATE");
    frame_text(frame, 160, 57, "DOWN  LOWER");
    frame_text(frame, 160, 70, "SPACE DROP");
    frame_text(frame, 160, 83, g->paused ? "P     RESUME" : "P     PAUSE");
    frame_text(frame, 160, 96, "ESC   EXIT");
    if (g->over)
        frame_text(frame, 160, 114, "ENTER RETRY");
    present(frame);
}

int main(void)
{
    if (!clock_available())
        return 1;
    game_init(&loop.game, ticks());
    render(&loop.game);
    loop.last = ticks();
    for (;;) {
        uint16_t held = keys();
        if (held & KEY_EXIT)
            break;
        if (advance(&loop, ticks(), held))
            render(&loop.game);
    }
    keys_cleanup();
    return 0;
}
