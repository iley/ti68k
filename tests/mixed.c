#include <stdint.h>
#include <string.h>

extern int32_t add_one(int32_t);
static int32_t (*volatile operation)(int32_t) = add_one;
static volatile int32_t dividend = -1234567;
static volatile int32_t divisor = 30000;
static volatile uint32_t zero;
static char buffer[12];

int main(void)
{
    if (zero || buffer[0] || buffer[11])
        return 1;
    zero = 7;
    if (memset(buffer, '!', sizeof buffer) != buffer ||
        memcpy(buffer, "abc", 3) != buffer ||
        memmove(buffer + 1, buffer, 3) != buffer + 1 ||
        memcmp(buffer, "aabc!", 5))
        return 2;
    if (dividend % divisor != -4567 || divisor * divisor != 900000000)
        return 3;
    return operation(-(dividend / divisor));
}
