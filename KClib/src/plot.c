#include "kc_video.h"

/* von plot_asm.s gelesen; beide 0 = setzen */
extern unsigned char kc_plot_keep, kc_plot_flip;

void KC_setPlotMode(unsigned char mode)
{
    kc_plot_keep = (mode == KC_PLOT_XOR) ? 0xFF : 0;    /* kein ODER */
    kc_plot_flip = (mode == KC_PLOT_SET) ? 0 : 0xFF;    /* XOR */
}

void KC_plot(unsigned int x, unsigned char y)
{
    kc_irm_on();
    kc_pset(x, y);
    kc_irm_off();
}
