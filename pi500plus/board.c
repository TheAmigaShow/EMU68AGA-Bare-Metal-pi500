// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>
#include "aga/chipset.h"

int pi500_render_pattern(aga_t *);
static uint8_t chipram[2 * 1024 * 1024];

typedef struct { uint32_t tag, capacity, length, value; } word_tag;
typedef struct { uint32_t tag, capacity, length, first, second; } pair_tag;
struct display_request {
    uint32_t bytes, response;
    pair_tag physical, virtual_size;
    word_tag depth, order;
    pair_tag allocation;
    word_tag pitch;
    uint32_t end;
};
static _Alignas(16) volatile struct display_request display = {
    sizeof display, 0,
    {0x48003, 8, 0, AGA_OUT_W, AGA_OUT_H},
    {0x48004, 8, 0, AGA_OUT_W, AGA_OUT_H},
    {0x48005, 4, 0, 32},
    {0x48006, 4, 0, 0},  // BGR order: blue is the low byte in memory.
    {0x40001, 8, 0, 4096, 0},
    {0x40008, 4, 0, 0},
    0
};

static int acquire_display(void)
{
    volatile uint32_t *mailbox = (volatile uint32_t *)0x107c013880UL;
    uint32_t message = (uint32_t)(uintptr_t)&display | 0xc0000008;
    __asm__ volatile("dsb sy" ::: "memory");
    while (mailbox[0x38 / 4] & (1u << 31)) {}
    mailbox[0x20 / 4] = message;
    do {
        while (mailbox[0x18 / 4] & (1u << 30)) {}
    } while (mailbox[0] != message);
    __asm__ volatile("dsb sy" ::: "memory");
    return display.response == 0x80000000 &&
           display.allocation.length == 0x80000008 &&
           display.pitch.length == 0x80000004 &&
           display.order.length == 0x80000004 &&
           display.order.value <= 1 && display.depth.value == 32 &&
           display.virtual_size.first >= AGA_OUT_W &&
           display.virtual_size.second >= AGA_OUT_H &&
           (display.allocation.first & 0x3fffffff) != 0 &&
           display.pitch.value >= AGA_OUT_W * 4 && !(display.pitch.value & 3) &&
           (uint64_t)display.pitch.value * AGA_OUT_H <= display.allocation.second;
}

static void present(const uint32_t *frame, uint32_t solid)
{
    uintptr_t base = display.allocation.first & 0x3fffffff;
    for (unsigned y = 0; y < AGA_OUT_H; ++y) {
        volatile uint32_t *row = (volatile uint32_t *)(base + y * display.pitch.value);
        for (unsigned x = 0; x < AGA_OUT_W; ++x) {
            uint32_t rgb = frame ? frame[y * AGA_OUT_W + x] : solid;
            if (display.order.value == 1)
                rgb = ((rgb & 255) << 16) | (rgb & 0xff00) | ((rgb >> 16) & 255);
            row[x] = rgb | 0xff000000;
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

void boot(void)
{
    if (!acquire_display()) return;
    present(NULL, 0x555555);
    aga_t *aga = aga_create(chipram, sizeof chipram, NULL);
    if (!aga || !pi500_render_pattern(aga)) {
        present(NULL, 0xff00ff);
        return;
    }
    present(aga_framebuffer(aga), 0);
}
