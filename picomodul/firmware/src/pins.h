/* GPIO-Belegung der Platine Rev B (pcb/mkpcb.py) fuer das WeAct RP2350B Core
 * Board. Alle Signale haengen direkt am Bus; GPIO 40-47 sind nicht 5-V-fest. */
#ifndef PINS_H
#define PINS_H

#define PIN_A0      1u      /* 1..16: A0-A15 */
#define PIN_MREQ    17u
#define PIN_IORQ    18u
#define PIN_RD      19u
#define PIN_WR      20u
#define PIN_MAD     21u
#define PIN_MEI     22u
#define PIN_MEO     24u
#define PIN_D0      32u     /* 32..39: D0-D7 */

#endif
