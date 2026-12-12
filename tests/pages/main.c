/* Beide Seiten des /4; jede Stufe wartet auf eine Taste. */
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
    KC_print(2, 2, "SEITE EINS");
    KC_setTile(2, 4, 0);
    KC_drawSprite(43, 33, &block);
    KC_setColor(2, 2, KC_COLOR(7, 2));

    KC_setDrawPage(0);
    KC_clear(KC_COLOR(7, 1));
    KC_print(2, 10, "SEITE NULL");
    KC_showPage(0);
    KC_waitKey();                       /* 1: nur Seite 0 */

    KC_showPage(1);
    KC_waitKey();                       /* 2: nur Seite 1 */

    KC_print(2, 12, "VERDECKT");        /* auf Seite 0 */
    KC_waitKey();                       /* 3: Anzeige unveraendert */

    KC_showPage(0);
    KC_waitKey();                       /* 4: Seite 0 mit Zusatz */

    KC_setDrawPage(1);                  /* beim Ende zuruecksetzen */
    KC_showPage(1);
}
