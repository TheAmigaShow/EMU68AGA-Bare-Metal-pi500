// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>
#include <stddef.h>

// Cleared by the entry stub. The chipset lives until power-off.
static _Alignas(16) uint8_t arena[4 * 1024 * 1024];
static size_t used;

void *calloc(size_t count, size_t size)
{
    size_t available = sizeof arena - used;
    if (count && size > available / count)
        return NULL;
    void *result = arena + used;
    used += (count * size + 15) & ~(size_t)15;
    return result;
}

void *memset(void *dst, int value, size_t n)
{
    uint8_t *out = dst;
    while (n--) *out++ = (uint8_t)value;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *out = dst;
    const uint8_t *in = src;
    while (n--) *out++ = *in++;
    return dst;
}
