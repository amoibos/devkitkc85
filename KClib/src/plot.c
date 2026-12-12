#include "kc_video.h"

/* read by plot_asm.s; both 0 = set */
extern unsigned char kc_plot_keep, kc_plot_flip;

void KC_setPlotMode(unsigned char mode)
{
    kc_plot_keep = (mode == KC_PLOT_XOR) ? 0xFF : 0;    /* no OR */
    kc_plot_flip = (mode == KC_PLOT_SET) ? 0 : 0xFF;    /* XOR */
}

void KC_plot(unsigned int x, unsigned char y)
{
    kc_irm_on();
    kc_pset(x, y);
    kc_irm_off();
}
