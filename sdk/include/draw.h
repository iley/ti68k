#ifndef TI68K_DRAW_H
#define TI68K_DRAW_H

#include <ti68k.h>

/* All drawing clips to the frame. Rectangles start at (x,y) and span w by h
   pixels. Nonpositive dimensions draw nothing. Zero clears, nonzero sets. */
void fill_rect(Frame frame, int16_t x, int16_t y, int16_t w, int16_t h, int black);
void draw_rect(Frame frame, int16_t x, int16_t y, int16_t w, int16_t h, int black);

/* Black 5x7 glyphs on a transparent background, advancing 6 pixels to the
   right from (x,y). Printable ASCII, lowercase folded to uppercase. */
#define FRAME_CHAR_WIDTH 6
#define FRAME_CHAR_HEIGHT 7
void frame_text(Frame frame, int16_t x, int16_t y, const char *text);
void frame_number(Frame frame, int16_t x, int16_t y, uint32_t value);

#endif
