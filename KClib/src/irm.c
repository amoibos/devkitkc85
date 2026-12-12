#include "kc_video.h"

static unsigned char irm_before;

/* CAOS erwartet nach der Rueckkehr den Zustand von vorher, deshalb merken. */
void kc_irm_on(void)
{
    LOCK();
    irm_before = port88 & IRM_BIT;
    port88 |= IRM_BIT;
    UNLOCK();
}

void kc_irm_off(void)
{
    if (!irm_before) {
        LOCK();
        port88 &= (unsigned char)~IRM_BIT;
        UNLOCK();
    }
}
