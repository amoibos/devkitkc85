/* CTC-Kanal 0 und 1 als Zeitgeber, jeder Nulldurchgang kippt den Ausgang.
   Die Lautstaerke steht invertiert in Port 89h (Bit 4..1; Bit 0 bleibt, wie
   es ist, weil der /4 es nicht fuer den Ton nutzt). */
#include "KClib.h"

__sfr __at(0x89) pio_b;
__sfr __at(0x8C) ctc0;
__sfr __at(0x8D) ctc1;

#define CTC_STOP       0x03
#define CTC_START_16   0x07         /* Zeitgeber, Vorteiler 16 */
#define CTC_START_256  0x27         /* Zeitgeber, Vorteiler 256 */

void KC_tone(unsigned char channel, unsigned int divider)
{
    unsigned char control = CTC_START_16;

    if (divider > 256) {
        control = CTC_START_256;
        if (divider > 4096)
            divider = 4096;
        divider = (divider + 8) >> 4;
    } else if (!divider) {
        control = CTC_STOP;
    }
    /* Steuerwort und Zeitkonstante gehoeren zusammen; 256 wird als 0
       geschrieben. */
    __asm__("di");
    if (channel == KC_RIGHT) {
        ctc0 = control;
        if (control != CTC_STOP)
            ctc0 = (unsigned char)divider;
    } else {
        ctc1 = control;
        if (control != CTC_STOP)
            ctc1 = (unsigned char)divider;
    }
    __asm__("ei");
}

void KC_setVolume(unsigned char volume)
{
    unsigned char bits;

    if (volume > 15)
        volume = 15;
    bits = (unsigned char)((15 - volume) << 1);
    __asm__("di");                  /* CAOS aendert andere Bits des Ports */
    pio_b = (pio_b & 0xE1) | bits;
    __asm__("ei");
}

void KC_silence(void)
{
    ctc0 = CTC_STOP;
    ctc1 = CTC_STOP;
}
