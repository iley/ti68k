#include "play.h"

void input_step(Input *input, uint16_t held, uint16_t repeat_mask,
                uint16_t delay, uint16_t interval)
{
    input->pressed = held & ~input->held;
    input->released = input->held & ~held;
    input->held = held;
    input->repeated = 0;
    for (unsigned i = 0; i < 8; ++i) {
        unsigned bit = 1u << i;
        if (!(held & repeat_mask & bit) || !interval || (input->pressed & bit)) {
            input->countdown[i] = delay;
        } else if (input->countdown[i] <= 1) {
            input->repeated |= bit;
            input->countdown[i] = interval;
        } else {
            --input->countdown[i];
        }
    }
}

uint32_t random_below(uint32_t *state, uint32_t bound)
{
    if (!bound)
        return 0;
    /* xorshift32 cycles through all nonzero words. Discard the incomplete
       bucket so each residue has the same number of representatives. */
    uint32_t x = *state ? *state : 0x9e3779b9u;
    uint32_t skip = UINT32_MAX % bound;
    do {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
    } while (x <= skip);
    *state = x;
    return x % bound;
}
