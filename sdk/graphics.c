#include <ti68k.h>

void sprite8(Frame frame, int16_t x, int16_t y, const uint8_t rows[8])
{
    for (int row = 0; row < 8; ++row) {
        int py = y + row;
        if (py < 0 || py >= SCREEN_HEIGHT)
            continue;
        for (int col = 0; col < 8; ++col) {
            int px = x + col;
            if (px >= 0 && px < SCREEN_WIDTH && (rows[row] & (0x80 >> col)))
                frame[py][px >> 3] |= 0x80 >> (px & 7);
        }
    }
}

#ifndef TI68K_HOST
void present(const uint8_t frame[SCREEN_HEIGHT][SCREEN_STRIDE])
{
    volatile uint8_t *lcd = (volatile uint8_t *)0x4c00;
    for (int y = 0; y < SCREEN_HEIGHT; ++y)
        for (int i = 0; i < SCREEN_STRIDE; ++i)
            *lcd++ = frame[y][i];
}
#endif
