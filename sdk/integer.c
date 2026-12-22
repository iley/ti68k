/* GCC's 32-bit integer runtime for a freestanding 68000.  Use only shifts,
   addition and subtraction so compiling these routines needs no libgcc. */
#include <stdint.h>

uint32_t __mulsi3(uint32_t a, uint32_t b)
{
    uint32_t product = 0;
    while (b) {
        if (b & 1)
            product += a;
        b >>= 1;
        a <<= 1;
    }
    return product;
}

/* Align the divisor with the dividend without overflowing, then determine
   one quotient bit per subtraction attempt.  For a zero divisor return
   quotient zero and leave the dividend as the remainder. */
static uint32_t divide(uint32_t n, uint32_t d, uint32_t *remainder)
{
    uint32_t quotient = 0;
    if (d) {
        uint32_t bit = 1;
        while (d <= (n >> 1)) {
            d <<= 1;
            bit <<= 1;
        }
        while (bit) {
            if (n >= d) {
                n -= d;
                quotient |= bit;
            }
            d >>= 1;
            bit >>= 1;
        }
    }
    *remainder = n;
    return quotient;
}

uint32_t __udivsi3(uint32_t n, uint32_t d)
{
    uint32_t remainder;
    return divide(n, d, &remainder);
}

uint32_t __umodsi3(uint32_t n, uint32_t d)
{
    uint32_t remainder;
    divide(n, d, &remainder);
    return remainder;
}

/* Negate in unsigned arithmetic so INT32_MIN has a representable magnitude. */
static uint32_t magnitude(int32_t value)
{
    return value < 0 ? -(uint32_t)value : (uint32_t)value;
}

int32_t __divsi3(int32_t n, int32_t d)
{
    uint32_t remainder;
    uint32_t q = divide(magnitude(n), magnitude(d), &remainder);
    return (int32_t)(((n < 0) != (d < 0)) ? -q : q);
}

int32_t __modsi3(int32_t n, int32_t d)
{
    uint32_t remainder;
    divide(magnitude(n), magnitude(d), &remainder);
    return (int32_t)(n < 0 ? -remainder : remainder);
}
