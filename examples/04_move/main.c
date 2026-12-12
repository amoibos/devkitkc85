/* Steer a figure with the arrow keys, a ball flies by itself.
   Only the changed cells are drawn. Q quits. */
#include "KClib.h"

#define EMPTY   0
#define PLAYER  1
#define BALL    2

static const unsigned char tiles[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x3C, 0x42, 0xA5, 0x81, 0xA5, 0x99, 0x42, 0x3C,
    0x00, 0x3C, 0x7E, 0x7E, 0x7E, 0x7E, 0x3C, 0x00,
};

void main(void)
{
    unsigned char x = 20, y = 16;
    unsigned char bx = 5, by = 5;
    signed char dx = 1, dy = 1;
    unsigned char frame = 0, key;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    KC_loadTiles(tiles, 0, 3);
    KC_print(0, 0, "ARROW KEYS    Q = QUIT");
    KC_setTile(x, y, PLAYER);

    do {
        KC_waitFrame();
        frame++;
        key = KC_getKey();

        if ((frame & 3) == 0) {                /* a good 12 steps per second */
            KC_setTile(x, y, EMPTY);
            if (key == KC_KEY_LEFT && x > 0)   x--;
            if (key == KC_KEY_RIGHT && x < 39) x++;
            if (key == KC_KEY_UP && y > 1)     y--;
            if (key == KC_KEY_DOWN && y < 31)  y++;

            KC_setTile(bx, by, EMPTY);
            if (bx == 0)  dx = 1;
            if (bx == 39) dx = -1;
            if (by == 1)  dy = 1;
            if (by == 31) dy = -1;
            bx += dx;
            by += dy;
            KC_setTile(bx, by, BALL);
            KC_setTile(x, y, PLAYER);
        }
    } while (key != 'Q');
}
