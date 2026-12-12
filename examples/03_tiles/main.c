#include "KClib.h"
#include "tiles.h"

#define FIRST ((unsigned char)128)

void main(void)
{
    unsigned char x, y;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    KC_loadTiles(tiles, FIRST, TILES_COUNT);

    /* fill the whole screen with all tiles */
    for (y = 0; y < 32; y++)
        for (x = 0; x < 40; x++)
            KC_setTile(x, y, FIRST + ((x + y) & 7));

    /* a coloured area */
    for (y = 12; y < 20; y++)
        for (x = 28; x < 36; x++)
            KC_setColor(x, y, KC_COLOR(6, 2));

    /* checks: these calls must not change the screen */
    KC_setTile(0, 0, 7);                    /* unknown numbers */
    KC_setTile(0, 0, (unsigned char)(FIRST + TILES_COUNT));
    KC_setTile(40, 0, (unsigned char)(FIRST + 1));           /* outside the screen */
    KC_setTile(0, 32, (unsigned char)(FIRST + 1));
    /* second block: overwrite first, then restore */
    KC_loadTiles(tiles + 8, 200, 2);
    KC_setTile(1, 0, FIRST);
    KC_setTile(1, 0, 200);
    KC_setTile(35, 0, FIRST);
    KC_loadTiles(tiles + 3 * 8, 220, 1);
    KC_setTile(35, 0, 220);                 /* right part of the screen */
    KC_waitKey();
}
