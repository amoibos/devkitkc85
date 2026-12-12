#include "kc_video.h"

#define CAOS_CCTL0  (*(const unsigned char **)0xB7A6)    /* Zeichen ab 20h */
#define BYTE_AT(a)  (*(volatile unsigned char *)(a))

unsigned char kc_model;
const unsigned char *kc_font;

/* /2, /3: Anfangsadressen jeder Pixel-Zellenzeile, links (Spalte 0..31) und
   rechts (Spalte 32..39). KC_init fuellt sie. */
unsigned char *kc_pixel_left[32], *kc_pixel_right[32];

/* /2, /3: Adresse eines Pixelbytes */
static unsigned char *pixel23(unsigned char x, unsigned char y)
{
    if (x < 32)
        return (unsigned char *)(0x8000 + x
            + ((y & 0x0C) << 3) + ((y & 0x03) << 7)
            + ((unsigned int)(y & 0xF0) << 5));
    return (unsigned char *)(0xA000 + (x - 32)
        + ((y & 0x30) >> 1) + ((y & 0x0C) << 3)
        + ((y & 0x03) << 7) + ((unsigned int)(y & 0xC0) << 3));
}

void KC_init(void)
{
    unsigned char saved, is4, y;

    for (y = 0; y < 32; y++) {
        kc_pixel_left[y] = pixel23(0, y << 3);
        kc_pixel_right[y] = pixel23(32, y << 3);
    }

    kc_irm_on();
    kc_font = CAOS_CCTL0;
    /* Nur der /4 hat zwei Ebenen unter derselben Adresse. */
    LOCK();
    saved = BYTE_AT(0x8000);
    BYTE_AT(0x8000) = 0x55;
    port84 = CAOS_PORT84 ^ COLOR_PLANE;
    BYTE_AT(0x8000) = 0xAA;
    port84 = CAOS_PORT84;
    is4 = BYTE_AT(0x8000) == 0x55;
    BYTE_AT(0x8000) = saved;
    UNLOCK();
    kc_irm_off();

    if (is4)
        kc_model = KC_MODEL_4;
    else  /* CAOS 2.2 hat seinen Zeichensatz bei E600h, 3.1 bei EE00h */
        kc_model = ((unsigned int)kc_font < 0xEE00) ? KC_MODEL_2 : KC_MODEL_3;
}

unsigned char KC_getModel(void)
{
    return kc_model;
}
