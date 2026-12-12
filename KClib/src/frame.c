#include "KClib.h"

/* CTC-Kanal 2 zaehlt den Bildaustastimpuls; CAOS laesst ihn fuer das Blinken
   mitlaufen. Es genuegt, auf die naechste Aenderung des Zaehlers zu warten. */
__sfr __at(0x8E) ctc2;

void KC_waitFrame(void)
{
    unsigned char count = ctc2;

    while (ctc2 == count)
        ;
}
