#ifndef TI68K_H
#define TI68K_H

#include <stdint.h>

void screen_clear(void);
/* Draw a null-terminated string at pixel coordinates in the current AMS font. */
void draw_text(int16_t x, int16_t y, const char *text);
/* Block until AMS returns a key code. */
int16_t wait_key(void);

/* Return the queued key code without consuming it, or zero. */
int16_t peek_key(void);

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 128
#define SCREEN_STRIDE (SCREEN_WIDTH / 8)
typedef uint8_t Frame[SCREEN_HEIGHT][SCREEN_STRIDE];

/* OR an 8x8 bitmap into a packed frame. Bit 7 is the leftmost pixel. */
void sprite8(Frame frame, int16_t x, int16_t y, const uint8_t rows[8]);
void present(const uint8_t frame[SCREEN_HEIGHT][SCREEN_STRIDE]);

#include "play.h"
#include "draw.h"
#endif
