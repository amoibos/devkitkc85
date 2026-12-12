#include "kc_video.h"

/* Bit 0: angezeigte Seite, Bit 2: Seite fuer CPU-Zugriffe. Die Kopie von
   CAOS wird mitgefuehrt, damit alle anderen Zugriffe die Seite behalten. */
extern unsigned char kc_pages_used;     /* in crt0: beim Ende zuruecksetzen */

static void select_page(unsigned char bit, unsigned char page)
{
    unsigned char value;

    if (kc_model != KC_MODEL_4)
        return;
    kc_pages_used = 1;
    LOCK();
    value = CAOS_PORT84 & (unsigned char)~bit;
    if (page)
        value |= bit;
    CAOS_PORT84 = value;
    port84 = value;
    UNLOCK();
}

void KC_setDrawPage(unsigned char page)
{
    select_page(0x04, page);
}

void KC_showPage(unsigned char page)
{
    select_page(0x01, page);
}
