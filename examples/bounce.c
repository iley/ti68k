#include <string.h>
#include <ti68k.h>

static Frame frame;
static const uint8_t ball[8] = {0x3c, 0x7e, 0xcf, 0xdf, 0xff, 0xff, 0x7e, 0x3c};

int main(void)
{
    int x = 0, y = 0, dx = 1, dy = 1;
    do {
        memset(frame, 0, sizeof frame);
        sprite8(frame, x, y, ball);
        present(frame);
        x += dx;
        y += dy;
        if (x == 0 || x == SCREEN_WIDTH - 8)
            dx = -dx;
        if (y == 0 || y == SCREEN_HEIGHT - 8)
            dy = -dy;
    } while (!peek_key());
    wait_key();
    return 0;
}
