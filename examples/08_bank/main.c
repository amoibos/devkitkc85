/* Liest 464 KByte aus dem ROM: prueft jede Bank und zeigt ihren Text. */
#include <KClib.h>
#include "build/data.h"

#define BANKS  (LEVELS_SIZE / KC_BANK_SIZE)
#define RESULT (*(volatile unsigned char *)0x3E00)  /* fuer den Test */

static char text[20];
static unsigned char cross[8];

/* Stichproben: jede 61. Adresse, so wechseln alle Adressbits */
static unsigned char check(unsigned char bank)
{
    unsigned int i;
    for (i = 61; i < KC_BANK_SIZE; i += 61)
        if (KC_BANK_WINDOW[i] != (unsigned char)(i ^ (i >> 8) ^ (bank * 5)))
            return 0;
    return 1;
}

void main(void)
{
    unsigned char bank, y, good = 0;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    if (!KC_openBanks()) {
        KC_print(1, 1, "KEIN M049 GEFUNDEN");
        KC_waitKey();
        return;
    }
    KC_print(1, 0, "480 KBYTE ROM");
    for (bank = 0; bank < BANKS; ++bank) {
        KC_bankCopy(text, LEVELS_BANK + bank, 0, sizeof text);
        y = 2 + (bank & 15);
        KC_print(bank < 16 ? 0 : 20, y, text);
        if (check(LEVELS_BANK + bank))
            ++good;
        else
            KC_print(bank < 16 ? 17 : 37, y, "!");
    }
    /* 8 Byte ueber die Grenze von Bank 1 nach Bank 2 */
    KC_bankCopy(cross, 1, KC_BANK_SIZE - 4, 8);
    if (cross[0] == (unsigned char)(0xFC ^ 0x3F ^ 5) && cross[4] == 'D'
        && cross[7] == 'S')
        ++good;
    RESULT = good;                  /* 30 = alles richtig */
    KC_print(1, 20, good == BANKS + 1 ? "ALLE BAENKE OK" : "FEHLER");
    KC_waitKey();
    KC_closeBanks();
}
