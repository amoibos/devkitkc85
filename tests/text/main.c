/* edge cases of KC_print */
#include "KClib.h"

void main(void)
{
    static char all[41];
    unsigned char i, c = 1;

    KC_init();
    KC_clear(KC_COLOR(7, 0));
    for (i = 0; i < 7; i++) {           /* all codes 01h..FFh */
        unsigned char n = 0;
        while (n < 40 && c) {
            all[n++] = c;
            c++;
        }
        all[n] = 0;
        KC_print(0, i, all);
    }
    KC_print(0, 9, "abcdefghijklmnopqrstuvwxyz `{|}~");
    KC_print(35, 10, "CUT OFF AT THE END OF THE ROW");
    KC_print(30, 11, "ACROSS THE BLOCK BOUNDARY");
    KC_print(39, 12, "XY");
    KC_print(40, 13, "NOT VISIBLE");
    KC_print(255, 14, "NOT VISIBLE");
    KC_print(0, 32, "NOT VISIBLE");
    KC_print(0, 255, "NOT VISIBLE");
    KC_print(5, 15, "");
    KC_print(0, 31, "LAST ROW");
    KC_waitKey();
}
