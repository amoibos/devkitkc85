#include "KClib.h"

/* Marke fuer die Zeitmessung im Emulator */
#define MARK  (*(volatile unsigned char *)0x3000)

static void shapes(void)
{
    unsigned int i;

    KC_line(0, 0, 319, 255);
    KC_line(319, 0, 0, 255);
    for (i = 0; i <= 80; i += 10) {
        KC_line(40, 128, 120, 88 + i);
        KC_line(240, 128, 200 + i, 40);
    }
    KC_line(0, 255, 319, 255);
    KC_line(319, 0, 319, 255);
    KC_line(300, 20, 400, 60);          /* rechts abgeschnitten */
    KC_line(7, 7, 7, 7);
    for (i = 0; i < 48; i += 3) {       /* Faecher in alle Richtungen */
        KC_line(160, 40, 136 + i, 16);
        KC_line(160, 40, 136 + i, 64);
        KC_line(160, 40, 136, 16 + i);
        KC_line(160, 40, 184, 16 + i);
    }
    KC_line(0, 230, 255, 231);          /* genau 256 Pixel */
    KC_line(200, 0, 201, 255);
    KC_line(500, 100, 280, 180);        /* von rechts herein */
    KC_circle(160, 128, 100);
    KC_circle(255, 128, 20);            /* ueber der Blockgrenze 256 */
    KC_circle(5, 5, 30);                /* links und oben abgeschnitten */
    KC_circle(310, 250, 40);
    KC_circle(100, 200, 0);
    KC_circle(110, 200, 1);
    for (i = 0; i < 320; i += 3)
        KC_plot(i, (unsigned char)(i & 255));
}

void main(void)
{
    unsigned char n;

    KC_init();
    KC_clear(KC_COLOR(7, 0));
    shapes();
    KC_waitKey();
    KC_setPlotMode(KC_PLOT_XOR);        /* alles zweimal: Bild unveraendert */
    shapes();
    shapes();
    KC_waitKey();
    KC_setPlotMode(KC_PLOT_CLEAR);      /* alles weg */
    shapes();
    KC_waitKey();
    KC_setPlotMode(KC_PLOT_SET);        /* 100 Linien zu je 256 Pixeln */
    MARK = 1;
    for (n = 0; n < 100; n++)
        KC_line(0, n, 255, n + 100);
    MARK = 2;
    KC_waitKey();
}
