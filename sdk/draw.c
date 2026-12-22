#include <draw.h>

/* Use 32-bit endpoints so even an offscreen right or bottom edge cannot
   wrap back into the frame. Right and bottom are exclusive. */
static void fill(Frame frame, int left, int top, int right, int bottom, int black)
{
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;
    if (bottom > SCREEN_HEIGHT) bottom = SCREEN_HEIGHT;
    if (left >= right || top >= bottom) return;

    int first = left >> 3;
    int last = (right - 1) >> 3;
    uint8_t head = 0xff >> (left & 7);
    uint8_t tail = 0xff << (7 - ((right - 1) & 7));
    if (first == last) head &= tail;
    for (int y = top; y < bottom; ++y) {
        uint8_t *row = frame[y];
        if (black) row[first] |= head;
        else row[first] &= ~head;
        if (first == last) continue;
        for (int i = first + 1; i < last; ++i)
            row[i] = black ? 0xff : 0;
        if (black) row[last] |= tail;
        else row[last] &= ~tail;
    }
}

void fill_rect(Frame frame, int16_t x, int16_t y, int16_t w, int16_t h, int black)
{
    fill(frame, x, y, x + w, y + h, black);
}

void draw_rect(Frame frame, int16_t x, int16_t y, int16_t w, int16_t h, int black)
{
    if (w <= 2 || h <= 2) {
        fill_rect(frame, x, y, w, h, black);
        return;
    }
    int right = x + w, bottom = y + h;
    fill(frame, x, y, right, y + 1, black);
    fill(frame, x, bottom - 1, right, bottom, black);
    fill(frame, x, y + 1, x + 1, bottom - 1, black);
    fill(frame, right - 1, y + 1, right, bottom - 1, black);
}

/* One row per byte, bit 4 at the left. */
static const uint8_t font[][FRAME_CHAR_HEIGHT] = {
    {0},                            /* space */
    {4,4,4,4,4,0,4},                /* ! */
    {10,10,10,0,0,0,0},             /* " */
    {10,10,31,10,31,10,10},         /* # */
    {4,15,20,14,5,30,4},            /* $ */
    {24,25,2,4,8,19,3},             /* % */
    {12,18,20,8,21,18,13},          /* & */
    {4,4,8,0,0,0,0},                /* ' */
    {2,4,8,8,8,4,2},                /* ( */
    {8,4,2,2,2,4,8},                /* ) */
    {0,4,21,14,21,4,0},             /* * */
    {0,4,4,31,4,4,0},               /* + */
    {0,0,0,0,0,4,8},                /* , */
    {0,0,0,31,0,0,0},               /* - */
    {0,0,0,0,0,0,4},                /* . */
    {0,1,2,4,8,16,0},               /* / */
    {14,17,19,21,25,17,14},         /* 0 */
    {4,12,4,4,4,4,14},              /* 1 */
    {14,17,1,2,4,8,31},             /* 2 */
    {30,1,1,14,1,1,30},             /* 3 */
    {2,6,10,18,31,2,2},             /* 4 */
    {31,16,16,30,1,1,30},           /* 5 */
    {6,8,16,30,17,17,14},           /* 6 */
    {31,1,2,4,8,8,8},               /* 7 */
    {14,17,17,14,17,17,14},         /* 8 */
    {14,17,17,15,1,2,12},           /* 9 */
    {0,4,4,0,4,4,0},                /* : */
    {0,4,4,0,4,4,8},                /* ; */
    {1,2,4,8,4,2,1},                /* < */
    {0,0,31,0,31,0,0},              /* = */
    {16,8,4,2,4,8,16},              /* > */
    {14,17,1,2,4,0,4},              /* ? */
    {14,17,23,21,23,16,14},         /* @ */
    {14,17,17,31,17,17,17},         /* A */
    {30,17,17,30,17,17,30},         /* B */
    {15,16,16,16,16,16,15},         /* C */
    {30,17,17,17,17,17,30},         /* D */
    {31,16,16,30,16,16,31},         /* E */
    {31,16,16,30,16,16,16},         /* F */
    {15,16,16,23,17,17,15},         /* G */
    {17,17,17,31,17,17,17},         /* H */
    {14,4,4,4,4,4,14},              /* I */
    {7,2,2,2,2,18,12},              /* J */
    {17,18,20,24,20,18,17},         /* K */
    {16,16,16,16,16,16,31},         /* L */
    {17,27,21,21,17,17,17},         /* M */
    {17,17,25,21,19,17,17},         /* N */
    {14,17,17,17,17,17,14},         /* O */
    {30,17,17,30,16,16,16},         /* P */
    {14,17,17,17,21,18,13},         /* Q */
    {30,17,17,30,20,18,17},         /* R */
    {15,16,16,14,1,1,30},           /* S */
    {31,4,4,4,4,4,4},               /* T */
    {17,17,17,17,17,17,14},         /* U */
    {17,17,17,17,17,10,4},          /* V */
    {17,17,17,21,21,21,10},         /* W */
    {17,17,10,4,10,17,17},          /* X */
    {17,17,10,4,4,4,4},             /* Y */
    {31,1,2,4,8,16,31},             /* Z */
    {14,8,8,8,8,8,14},              /* [ */
    {0,16,8,4,2,1,0},               /* backslash */
    {14,2,2,2,2,2,14},              /* ] */
    {4,10,17,0,0,0,0},              /* ^ */
    {0,0,0,0,0,0,31},               /* _ */
    {8,4,0,0,0,0,0},                /* grave */
    {3,4,4,8,4,4,3},                /* { */
    {4,4,4,4,4,4,4},                /* | */
    {24,4,4,2,4,4,24},              /* } */
    {0,0,8,21,2,0,0},               /* ~ */
};

void frame_text(Frame frame, int16_t x, int16_t y, const char *text)
{
    for (int px = x; px < SCREEN_WIDTH && *text; px += FRAME_CHAR_WIDTH) {
        unsigned char c = *text++;
        if (px <= -5) continue;
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c < ' ' || c > '~') c = '?';
        /* The table omits lowercase letters. */
        const uint8_t *glyph = font[c - ' ' - (c > 'z' ? 26 : 0)];
        /* Shift each row into two adjacent bytes, then clip each byte. */
        int col = px < 0 ? -1 : px >> 3;
        int shift = 11 - (px - col * 8);
        for (int i = 0; i < FRAME_CHAR_HEIGHT; ++i) {
            int py = y + i;
            if (py < 0 || py >= SCREEN_HEIGHT) continue;
            uint16_t bits = glyph[i] << shift;
            if (col >= 0) frame[py][col] |= bits >> 8;
            if (col + 1 < SCREEN_STRIDE) frame[py][col + 1] |= bits;
        }
    }
}

void frame_number(Frame frame, int16_t x, int16_t y, uint32_t value)
{
    char digits[11];
    char *start = digits + 10;
    *start = 0;
    do {
        uint32_t quotient = value / 10;
        *--start = '0' + (value - quotient * 10);
        value = quotient;
    } while (value);
    frame_text(frame, x, y, start);
}
