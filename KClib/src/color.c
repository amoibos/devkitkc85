#include "kc_video.h"

/* /2, /3: Adresse eines Farbbytes, row = Pixelzeile / 4 (0..63) */
static unsigned char *color23(unsigned char x, unsigned char row)
{
    if (x < 32)
        return (unsigned char *)(0xA800 + x + ((unsigned int)row << 5));
    return (unsigned char *)(0xB000 + (x - 32)
        + ((row & 0x0C) << 1) + ((row & 0x03) << 5)
        + ((unsigned int)(row & 0x30) << 3));
}

void KC_setColor(unsigned char x, unsigned char y, unsigned char color)
{
    if (x >= 40 || y >= 32)
        return;
    kc_irm_on();
    if (kc_model == KC_MODEL_4) {
        LOCK();
        port84 = CAOS_PORT84 ^ COLOR_PLANE;
        {
            unsigned char *p =
                (unsigned char *)(0x8000 + ((unsigned int)x << 8) + (y << 3));
            *p = color;
            kc_spread(p, 8);
        }
        port84 = CAOS_PORT84;
        UNLOCK();
    } else {
        /* zwei Farbzeilen je Zelle, 20h auseinander */
        unsigned char *p = color23(x, y << 1);
        p[0] = color;
        p[0x20] = color;
    }
    kc_irm_off();
}
