#include "kc_video.h"

static void fill(unsigned char *p, unsigned int n, unsigned char value)
{
    *p = value;
    kc_spread(p, n);
}

void KC_clear(unsigned char color)
{
    unsigned char x;

    kc_irm_on();
    if (kc_model == KC_MODEL_4) {
        for (x = 0; x < 40; x++) {
            unsigned char *p = (unsigned char *)(0x8000 + ((unsigned int)x << 8));
            fill(p, 256, 0);
            /* je Spalte sperren, damit Tasten nicht verloren gehen */
            LOCK();
            port84 = CAOS_PORT84 ^ COLOR_PLANE;
            fill(p, 256, color);
            port84 = CAOS_PORT84;
            UNLOCK();
        }
    } else {
        fill((unsigned char *)0x8000, 0x2800, 0);      /* Pixel */
        fill((unsigned char *)0xA800, 0x0A00, color);  /* Farben */
    }
    kc_irm_off();
}
