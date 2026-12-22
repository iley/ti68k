#include <ti68k.h>

int main(void)
{
    screen_clear();
    draw_text(20, 40, "Hello, TI-68k!");
    wait_key();
    return 0;
}
