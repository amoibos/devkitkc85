#include "KClib.h"

/* CTC channel 2 counts the vertical blanking pulse; CAOS keeps it running
   for blinking. It is enough to wait for the next change of the counter. */
__sfr __at(0x8E) ctc2;

void KC_waitFrame(void)
{
    unsigned char count = ctc2;

    while (ctc2 == count)
        ;
}
