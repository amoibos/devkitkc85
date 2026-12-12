#include "KClib.h"

/* Variablen der CAOS-Tastaturroutine (IX = 01F0h) */
#define CAOS_FLAGS (*(volatile unsigned char *)0x01F8)  /* Bit 0: Taste neu */
#define CAOS_KEY   (*(volatile unsigned char *)0x01FD)  /* 0 nach Loslassen */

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
