#ifndef TI68K_PLAY_H
#define TI68K_PLAY_H

#include <stdint.h>

enum {
    KEY_LEFT = 1, KEY_RIGHT = 2, KEY_UP = 4, KEY_DOWN = 8,
    KEY_DROP = 16, KEY_PAUSE = 32, KEY_START = 64, KEY_EXIT = 128
};

#ifdef TI68K_HOST
#define TICKS_PER_SECOND 1000u
#else
#define TICKS_PER_SECOND 20u
#endif

int clock_available(void);
uint32_t ticks(void);
uint16_t keys(void);
void keys_cleanup(void);

/* Unsigned subtraction tolerates one counter rollover between samples. */
static inline uint32_t elapsed_ticks(uint32_t now, uint32_t then)
{
    return now - then;
}

/* Zero-initialize before the first sample. Delay and interval are measured
   in calls to input_step. A zero interval disables repeat. */
typedef struct {
    uint16_t held, pressed, released, repeated;
    uint16_t countdown[8];
} Input;

void input_step(Input *input, uint16_t held, uint16_t repeat_mask,
                uint16_t delay, uint16_t interval);

/* Supply a writable seed. A zero bound returns zero without advancing. */
uint32_t random_below(uint32_t *state, uint32_t bound);

#endif
