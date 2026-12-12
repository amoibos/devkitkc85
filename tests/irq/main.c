/* Laesst Code mit IX als Rahmenzeiger laufen, waehrend Tasten gedrueckt
   werden, und prueft, ob dabei Speicher auf dem Stack veraendert wird. */
#include "KClib.h"

#define CAOS_FLAGS (*(volatile unsigned char *)0x01F8)  /* Bit 0: Taste da */

static unsigned int keys;

static void spin(void)
{
    volatile unsigned char local[4];
    unsigned int i;

    for (i = 0; i < 2000; i++) {
        local[i & 3] = (unsigned char)i;
        if (CAOS_FLAGS & 1) {
            CAOS_FLAGS &= ~1;
            keys++;
        }
    }
}

static unsigned int guarded(void)
{
    volatile unsigned char guard[32];
    unsigned char i;
    unsigned int errors = 0;

    for (i = 0; i < 32; i++)
        guard[i] = 0x5A;
    spin();
    for (i = 0; i < 32; i++)
        if (guard[i] != 0x5A) {
            errors++;
            guard[i] = 0x5A;
        }
    return errors;
}

void main(void)
{
    unsigned int errors = 0;
    unsigned char round;

    KC_puts("TEST LAEUFT\r\n");
    for (round = 0; round < 60; round++)
        errors += guarded();
    KC_puts(keys ? "TASTEN ERKANNT\r\n" : "KEINE TASTE\r\n");
    KC_puts(errors ? "FEHLER\r\n" : "SPEICHER OK\r\n");
}
