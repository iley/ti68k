/* Compare the clock and matrix map with the physical keyboard. */
#include <ti68k.h>
#include <string.h>

static Frame frame;

int main(void)
{
    if (!clock_available())
        return 1;
    uint32_t start = ticks(), previous = UINT32_MAX;
    uint16_t last = 0;
    for (;;) {
        uint16_t held = keys();
        if (held & KEY_EXIT)
            break;
        uint32_t elapsed = elapsed_ticks(ticks(), start);
        if (elapsed == previous && held == last)
            continue;
        previous = elapsed;
        last = held;
        memset(frame, 0, sizeof frame);
        frame_text(frame, 8, 8, "TICKS");
        frame_number(frame, 80, 8, elapsed);
        frame_text(frame, 8, 22, "PER SECOND");
        frame_number(frame, 80, 22, TICKS_PER_SECOND);
        frame_text(frame, 8, 44, "HELD");
        frame_number(frame, 80, 44, held);
        if (held & KEY_LEFT) frame_text(frame, 8, 60, "LEFT");
        if (held & KEY_RIGHT) frame_text(frame, 56, 60, "RIGHT");
        if (held & KEY_UP) frame_text(frame, 104, 60, "UP");
        if (held & KEY_DOWN) frame_text(frame, 152, 60, "DOWN");
        if (held & KEY_DROP) frame_text(frame, 8, 76, "SPACE");
        if (held & KEY_PAUSE) frame_text(frame, 56, 76, "P");
        if (held & KEY_START) frame_text(frame, 104, 76, "ENTER");
        frame_text(frame, 8, 108, "ESC TO EXIT");
        present(frame);
    }
    keys_cleanup();
    return 0;
}
