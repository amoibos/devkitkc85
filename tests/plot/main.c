#include "KClib.h"

/* marker for the time measurement in the emulator */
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
    KC_line(300, 20, 400, 60);          /* clipped on the right */
    KC_line(7, 7, 7, 7);
    for (i = 0; i < 48; i += 3) {       /* fan in all directions */
        KC_line(160, 40, 136 + i, 16);
        KC_line(160, 40, 136 + i, 64);
        KC_line(160, 40, 136, 16 + i);
        KC_line(160, 40, 184, 16 + i);
    }
    KC_line(0, 230, 255, 231);          /* exactly 256 pixels */
    KC_line(200, 0, 201, 255);
    KC_line(500, 100, 280, 180);        /* coming in from the right */
    KC_circle(160, 128, 100);
    KC_circle(255, 128, 20);            /* across the block boundary 256 */
    KC_circle(5, 5, 30);                /* clipped at the left and top */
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
    KC_setPlotMode(KC_PLOT_XOR);        /* everything twice: screen unchanged */
    shapes();
    shapes();
    KC_waitKey();
    KC_setPlotMode(KC_PLOT_CLEAR);      /* everything gone */
    shapes();
    KC_waitKey();
    KC_setPlotMode(KC_PLOT_SET);        /* 100 lines of 256 pixels each */
    MARK = 1;
    for (n = 0; n < 100; n++)
        KC_line(0, n, 255, n + 100);
    MARK = 2;
    KC_waitKey();
}
