#include "KClib.h"

/* variables of the CAOS keyboard routine (IX = 01F0h) */
#define CAOS_FLAGS (*(volatile unsigned char *)0x01F8)  /* bit 0: new key */
#define CAOS_KEY   (*(volatile unsigned char *)0x01FD)  /* 0 after release */

static unsigned char last_key;

unsigned char KC_getKey(void)
{
    return CAOS_KEY;
}

unsigned char KC_getKeyPressed(void)
{
    unsigned char key = CAOS_KEY;

    if (key == last_key)
        return KC_KEY_NONE;
    last_key = key;
    return key;
}

void KC_waitKey(void)
{
    CAOS_FLAGS &= ~1;
    while (!(CAOS_FLAGS & 1))
        ;
    CAOS_FLAGS &= ~1;
}
