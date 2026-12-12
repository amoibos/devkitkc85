#include <string.h>
#include "kc_video.h"

/* /2, /3: offset of pixel line 0..7 from the start of the cell */
static const unsigned int line23[8] = {
    0x000, 0x080, 0x100, 0x180, 0x020, 0x0A0, 0x120, 0x1A0
};

void KC_scrollUp(unsigned char top, unsigned char bottom)
{
    unsigned char x, y, line;

    if (bottom > 31 || top > bottom)
        return;
    kc_irm_on();
    if (kc_model == KC_MODEL_4) {
        unsigned int length = (unsigned int)(bottom - top) << 3;
        for (x = 0; x < 40; x++) {
            unsigned char *p = (unsigned char *)(0x8000
                + ((unsigned int)x << 8) + ((unsigned int)top << 3));
            memcpy(p, p + 8, length);
            memset(p + length, 0, 8);
        }
    } else {
        for (y = top; y <= bottom; y++) {
            for (line = 0; line < 8; line++) {
                unsigned int off = line23[line];
                if (y == bottom) {
                    memset(kc_pixel_left[y] + off, 0, 32);
                    memset(kc_pixel_right[y] + off, 0, 8);
                } else {
                    memcpy(kc_pixel_left[y] + off, kc_pixel_left[y + 1] + off, 32);
                    memcpy(kc_pixel_right[y] + off, kc_pixel_right[y + 1] + off, 8);
                }
            }
        }
    }
    kc_irm_off();
}
