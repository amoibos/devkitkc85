/* both pages of the /4; every stage waits for a key */
#include "KClib.h"

static const unsigned char tile[] = {
    0xFF, 0x81, 0xBD, 0xA5, 0xA5, 0xBD, 0x81, 0xFF,
};
static const unsigned char block_data[] = { 0xF0, 0xF0, 0xF0, 0xF0 };
static const KC_sprite block = { 1, 4, block_data };

void main(void)
{
    KC_init();
    KC_loadTiles(tile, 0, 1);

    KC_setDrawPage(1);
    KC_clear(KC_COLOR(0, 6));
    KC_print(2, 2, "PAGE ONE");
    KC_setTile(2, 4, 0);
    KC_drawSprite(43, 33, &block);
    KC_setColor(2, 2, KC_COLOR(7, 2));

    KC_setDrawPage(0);
    KC_clear(KC_COLOR(7, 1));
    KC_print(2, 10, "PAGE ZERO");
    KC_showPage(0);
    KC_waitKey();                       /* 1: page 0 only */

    KC_showPage(1);
    KC_waitKey();                       /* 2: page 1 only */

    KC_print(2, 12, "HIDDEN");        /* on page 0 */
    KC_waitKey();                       /* 3: display unchanged */

    KC_showPage(0);
    KC_waitKey();                       /* 4: page 0 with the addition */

    KC_setDrawPage(1);                  /* reset at the end */
    KC_showPage(1);
}
