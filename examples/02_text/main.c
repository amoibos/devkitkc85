#include "KClib.h"

void main(void)
{
    static char line[41];
    unsigned char i;

    KC_init();
    KC_clear(KC_COLOR(7, 1));                 /* weiss auf blau */

    /* alle 32 Zeilen, ueber die Grenze bei Spalte 32 hinweg */
    for (i = 0; i < 32; i++) {
        line[0] = 'A' + (i % 26);
        line[1] = 0;
        KC_print(0, i, line);
        KC_print(39, i, line);
    }
    for (i = 0; i < 40; i++)
        line[i] = 0x20 + i;
    line[40] = 0;
    KC_print(0, 0, line);
    for (i = 0; i < 24; i++)
        line[i] = 0x48 + i;
    line[24] = 0;
    KC_print(8, 31, line);

    KC_print(3, 3, "devkitKC85");
    KC_print(28, 17, "UEBER SPALTE 32");      /* wird abgeschnitten */
    KC_print(3, 5, KC_getModel() == KC_MODEL_2 ? "KC85/2" :
                   KC_getModel() == KC_MODEL_3 ? "KC85/3" : "KC85/4");

    KC_print(3, 8, "FARBEN");
    for (i = 0; i < 16; i++) {
        KC_print(3 + i * 2, 10, "X");
        KC_setColor(3 + i * 2, 10, KC_COLOR(i, 0));
        KC_setColor(3 + i * 2, 12, KC_COLOR(0, i & 7));
    }
    KC_setColor(39, 31, KC_COLOR(1, 6));

    KC_waitKey();
}
