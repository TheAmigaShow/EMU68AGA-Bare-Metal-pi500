// SPDX-License-Identifier: GPL-2.0-only
#include "aga/chipset.h"

/* Render through COLOR00 and the emulated PAL beam, so the visible bars
 * exercise the same AGA core used by the Pi 4 system. */
int pi500_render_pattern(aga_t *aga)
{
    static const uint16_t colors[] = {0xf00, 0x0f0, 0x00f};
    static const uint32_t expected[] = {0xff0000, 0x00ff00, 0x0000ff};
    if (aga_read(aga, DENISEID, 2) != DENISEID_LISA)
        return 0;

    const int start = aga_frame_count(aga);
    while (aga_frame_count(aga) == start) {
        int row = aga_get_vpos(aga) - AGA_OUT_TOP;
        if (row >= 0 && row < AGA_OUT_H)
            aga_write(aga, COLOR00, colors[row * 3 / AGA_OUT_H], 2);
        aga_run_line(aga);
    }
    const uint32_t *pixels = aga_framebuffer(aga);
    for (int band = 0; band < 3; ++band) {
        int row = (2 * band + 1) * AGA_OUT_H / 6;
        if ((pixels[row * AGA_OUT_W + AGA_OUT_W / 2] & 0xffffff) != expected[band])
            return 0;
    }
    return 1;
}
