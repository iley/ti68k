#include <string.h>
#include <stdint.h>

void *memset(void *dst, int value, size_t count)
{
    unsigned char *p = dst;
    while (count--)
        *p++ = (unsigned char)value;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t count)
{
    unsigned char *p = dst;
    const unsigned char *q = src;
    while (count--)
        *p++ = *q++;
    return dst;
}

void *memmove(void *dst, const void *src, size_t count)
{
    if ((uintptr_t)dst <= (uintptr_t)src)
        return memcpy(dst, src, count);
    unsigned char *p = dst;
    const unsigned char *q = src;
    while (count) {
        --count;
        p[count] = q[count];
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t count)
{
    const unsigned char *p = a, *q = b;
    while (count--) {
        int diff = *p++ - *q++;
        if (diff)
            return diff;
    }
    return 0;
}
