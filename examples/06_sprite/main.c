/* Ein Sprite pixelweise mit den Pfeiltasten bewegen, vor einem Hintergrund.
   Ende mit Q. */
#include "KClib.h"
#include "ghost.h"

static const unsigned char dots[] = {
    0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00,
};

void main(void)
{
    unsigned int x = 152, new_x;
    unsigned char y = 120, new_y, col, row, key;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    KC_loadTiles(dots, 0, 1);
    for (row = 1; row < 32; row++)
        for (col = 0; col < 40; col++)
            KC_setTile(col, row, 0);
    KC_print(0, 0, "PFEILTASTEN   Q = ENDE");
    KC_drawSprite(x, y, &ghost);

    do {
        KC_waitFrame();
        key = KC_getKey();
        new_x = x;
        new_y = y;
        if (key == KC_KEY_LEFT && x >= 2)   new_x -= 2;
        if (key == KC_KEY_RIGHT && x < 304) new_x += 2;
        if (key == KC_KEY_UP && y >= 10)    new_y -= 2;
        if (key == KC_KEY_DOWN && y < 240)  new_y += 2;
        if (new_x != x || new_y != y) {
            KC_eraseSprite(x, y, &ghost);
            x = new_x;
            y = new_y;
            KC_drawSprite(x, y, &ghost);
        }
    } while (key != 'Q');
}
