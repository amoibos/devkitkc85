/* Drei Figuren fliegen ueber den Bildschirm. Auf dem /4 wird auf der
   verdeckten Seite gezeichnet und dann umgeschaltet, das flimmert nicht.
   /2 und /3 haben nur eine Seite. Ende mit Q. */
#include "KClib.h"
#include "ghost.h"

#define COUNT 3

static unsigned int x[COUNT] = { 20, 140, 250 };
static unsigned char y[COUNT] = { 30, 100, 180 };
static signed char dx[COUNT] = { 2, -2, 2 };
static signed char dy[COUNT] = { 2, 2, -2 };

/* wo die Figuren auf jeder Seite stehen */
static unsigned int drawn_x[2][COUNT];
static unsigned char drawn_y[2][COUNT];

void main(void)
{
    unsigned char pages, page, i;

    KC_init();
    pages = KC_getModel() == KC_MODEL_4 ? 2 : 1;
    for (page = 0; page < pages; page++) {
        KC_setDrawPage(page);
        KC_clear(KC_COLOR(7, 1));
        KC_print(0, 0, pages == 2 ? "ZWEI SEITEN   Q = ENDE"
                                  : "EINE SEITE    Q = ENDE");
        for (i = 0; i < COUNT; i++) {
            drawn_x[page][i] = x[i];
            drawn_y[page][i] = y[i];
            KC_drawSprite(x[i], y[i], &ghost);
        }
    }

    page = pages - 1;
    KC_showPage(pages == 2 ? 0 : page);
    do {
        KC_setDrawPage(page);
        for (i = 0; i < COUNT; i++) {
            if (x[i] <= 2)   dx[i] = 2;
            if (x[i] >= 302) dx[i] = -2;
            if (y[i] <= 10)  dy[i] = 2;
            if (y[i] >= 238) dy[i] = -2;
            x[i] += dx[i];
            y[i] += dy[i];

            KC_eraseSprite(drawn_x[page][i], drawn_y[page][i], &ghost);
            KC_drawSprite(x[i], y[i], &ghost);
            drawn_x[page][i] = x[i];
            drawn_y[page][i] = y[i];
        }
        KC_waitFrame();
        KC_showPage(page);
        if (pages == 2)
            page ^= 1;
    } while (KC_getKey() != 'Q');
}
