#include "kc_video.h"

static unsigned int center_x;
static unsigned char center_y;

/* Zeile ausserhalb 0..255 entfaellt; die Spalte prueft kc_pset. */
static void row(unsigned char a, int y)
{
    if ((unsigned int)y > 255)
        return;
    kc_pset(center_x + a, y);
    if (a)
        kc_pset(center_x - a, y);
}

/* die vier Spiegelbilder, jedes nur einmal (wichtig fuer XOR) */
static void mirror(unsigned char a, unsigned char b)
{
    row(a, (int)center_y + b);
    if (b)
        row(a, (int)center_y - b);
}

void KC_circle(unsigned int x, unsigned char y, unsigned char radius)
{
    unsigned char a = radius, b = 0;
    int d = 1 - (int)radius;

    center_x = x;
    center_y = y;
    kc_irm_on();
    while (b <= a) {
        mirror(a, b);
        if (a != b)
            mirror(b, a);
        b++;
        if (d < 0) {
            d += 2 * b + 1;
        } else {
            if (!a)
                break;
            a--;
            d += 2 * ((int)b - a) + 1;
        }
    }
    kc_irm_off();
}
