#include <assert.h>
#include <string.h>
#include "loop.h"

static void transitions(void)
{
    Input in = {0};
    for (int step = 0; step < 10; ++step) {
        uint16_t held = (step < 8 ? KEY_LEFT : 0) | (step >= 2 ? KEY_UP : 0);
        input_step(&in, held, KEY_LEFT, 3, 2);
        assert(in.held == held);
        assert(in.pressed == (step == 0 ? KEY_LEFT : step == 2 ? KEY_UP : 0));
        assert(in.released == (step == 8 ? KEY_LEFT : 0));
        assert(in.repeated == (step == 3 || step == 5 || step == 7 ? KEY_LEFT : 0));
    }
}

static void replay(void)
{
    Loop fast = {0}, slow = {0};
    game_init(&fast.game, 42);
    game_init(&slow.game, 42);
    fast.last = slow.last = UINT32_MAX - 2;
    /* Same 300 ms of each input, with either frequent or batched draws. */
    const uint16_t script[] = { KEY_LEFT | KEY_UP, 0, KEY_DROP, KEY_RIGHT,
                                KEY_DOWN, KEY_DROP, 0, 0, 0 };
    uint32_t chunk = TICKS_PER_SECOND * 3 / 10;
    for (unsigned i = 0; i < sizeof script / sizeof script[0]; ++i) {
        for (unsigned j = 0; j < chunk; ++j)
            advance(&fast, fast.last + 1, script[i]);
        advance(&slow, slow.last + chunk, script[i]);
        assert(!memcmp(&fast.game, &slow.game, sizeof(Game)));
    }
    assert(fast.game.score && fast.game.active.y == 1);
    advance(&fast, fast.last + chunk, KEY_PAUSE);
    assert(fast.game.paused);
    advance(&fast, fast.last + chunk, 0);
    advance(&fast, fast.last + 600 * TICKS_PER_SECOND, KEY_PAUSE);
    assert(!fast.game.paused && fast.game.active.y == 1);
    assert(fast.game.elapsed == 19);
    advance(&fast, fast.last, KEY_LEFT);
    int x = fast.game.active.x;
    advance(&fast, fast.last + TICKS_PER_SECOND / 20, 0);
    assert(fast.game.active.x == x - 1);
}

int main(void)
{
    transitions();
    replay();
    uint32_t seed = 0;
    assert(random_below(&seed, 0) == 0 && seed == 0);
    for (unsigned i = 1; i < 1000; ++i)
        assert(random_below(&seed, i) < i);
    return 0;
}
