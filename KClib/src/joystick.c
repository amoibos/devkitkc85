#include "KClib.h"

/* PIO des M008, Port A: je Richtung und Knopf ein Bit, gedrueckt = 0 */
__sfr __at(0x90) joy_data;
__sfr __at(0x92) joy_control;

#define PIO_BIT_MODE    0xCF
#define PIO_ALL_INPUTS  0xFF
#define PIO_IRQ_OFF     0x07

#define JOY_MASK        (KC_JOY_UP | KC_JOY_DOWN | KC_JOY_LEFT \
                         | KC_JOY_RIGHT | KC_JOY_FIRE)
#define JOY_VERTICAL    (KC_JOY_UP | KC_JOY_DOWN)
#define JOY_HORIZONTAL  (KC_JOY_LEFT | KC_JOY_RIGHT)

unsigned char KC_getJoystick(void)
{
    static unsigned char ready;

    if (!ready) {
        joy_control = PIO_BIT_MODE;
        joy_control = PIO_ALL_INPUTS;
        joy_control = PIO_IRQ_OFF;
        ready = 1;
    }
    /* ohne Modul liest der Port FFh, also nichts gedrueckt */
    unsigned char state = (unsigned char)~joy_data & JOY_MASK;

    /* Gegenrichtungen zugleich gibt es nicht. JKCEMU liefert das vor der
       ersten Bewegung. */
    if ((state & JOY_VERTICAL) == JOY_VERTICAL
        || (state & JOY_HORIZONTAL) == JOY_HORIZONTAL)
        return 0;
    return state;
}
