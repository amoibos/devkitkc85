/* lines and circles */
#include "KClib.h"

void main(void)
{
    unsigned int i;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    for (i = 0; i < 256; i += 16) {
        KC_line(0, i, i, 255);
        KC_line(319, 255 - i, 319 - i, 0);
    }
    for (i = 10; i <= 100; i += 15)
        KC_circle(160, 128, i);
    KC_print(15, 0, "GRAPHICS");
    KC_waitKey();
}
