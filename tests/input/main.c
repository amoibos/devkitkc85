/* Wartet 250 Bilder (etwa 5 s), dann auf eine Taste, und zeigt danach die
   gehaltene Taste und die Zahl der neuen Tastendruecke. Ende mit Q. */
#include "KClib.h"

static void show(unsigned char y, unsigned char value)
{
    static char text[3];

    text[0] = "0123456789ABCDEF"[value >> 4];
    text[1] = "0123456789ABCDEF"[value & 15];
    KC_print(10, y, text);
}

void main(void)
{
    unsigned char key, presses = 0;
    unsigned int i;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    for (i = 0; i < 250; i++)
        KC_waitFrame();
    KC_waitKey();

    KC_print(0, 0, "TASTE:");
    KC_print(0, 1, "ANZAHL:");
    while (KC_getKey())
        ;
    KC_getKeyPressed();
    do {
        KC_waitFrame();
        key = KC_getKeyPressed();
        if (key)
            presses++;
        show(0, KC_getKey());
        show(1, presses);
    } while (key != 'Q');
}
