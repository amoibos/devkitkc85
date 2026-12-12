#include "kc_video.h"

/* read and modified by line_asm.s */
unsigned int kc_line_major, kc_line_minor;
unsigned char kc_line_column, kc_line_y, kc_line_mask;
unsigned char kc_line_left, kc_line_up, kc_line_steep;

void kc_line_run(void);

/* Lines leaving on the right: pixel by pixel, kc_pset clips */
static void clipped(unsigned int x, unsigned char y)
{
    unsigned int i = 0, error = kc_line_major >> 1;
    unsigned char across, along;

    for (;;) {
        kc_pset(x, y);
        if (i++ == kc_line_major)
            return;
        along = 1;
        across = 0;
        if (error < kc_line_minor) {
            error += kc_line_major;
            across = 1;
        }
        error -= kc_line_minor;
        if (kc_line_steep ? across : along)
            x += kc_line_left ? 0xFFFF : 1;
        if (kc_line_steep ? along : across)
            y += kc_line_up ? 0xFF : 1;
    }
}

/* Bresenham: along the longer axis every step moves */
void KC_line(unsigned int x0, unsigned char y0,
             unsigned int x1, unsigned char y1)
{
    unsigned int w;
    unsigned char h;

    kc_line_left = x1 < x0;
    w = kc_line_left ? x0 - x1 : x1 - x0;
    kc_line_up = y1 < y0;
    h = kc_line_up ? y0 - y1 : y1 - y0;
    kc_line_steep = h > w;
    kc_line_major = kc_line_steep ? h : w;
    kc_line_minor = kc_line_steep ? w : h;

    kc_irm_on();
    if (x0 < 320 && x1 < 320) {
        kc_line_column = (unsigned char)(x0 >> 3);
        kc_line_mask = 0x80 >> ((unsigned char)x0 & 7);
        kc_line_y = y0;
        kc_line_run();
    } else {
        clipped(x0, y0);
    }
    kc_irm_off();
}
