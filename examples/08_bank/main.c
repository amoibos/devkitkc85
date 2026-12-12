/* Reads 464 KB from the ROM: checks every bank and shows its text. */
#include <KClib.h>
#include "build/data.h"

#define BANKS  (LEVELS_SIZE / KC_BANK_SIZE)
#define RESULT (*(volatile unsigned char *)0x3E00)  /* for the test */

static char text[20];
static unsigned char cross[8];

/* samples: every 61st address, so all address bits change */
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
        KC_print(1, 1, "NO M049 FOUND");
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
    /* 8 bytes across the boundary from bank 1 to bank 2 */
    KC_bankCopy(cross, 1, KC_BANK_SIZE - 4, 8);
    if (cross[0] == (unsigned char)(0xFC ^ 0x3F ^ 5) && cross[4] == 'T'
        && cross[7] == 'S')
        ++good;
    RESULT = good;                  /* 30 = everything correct */
    KC_print(1, 20, good == BANKS + 1 ? "ALL BANKS OK" : "ERROR");
    KC_waitKey();
    KC_closeBanks();
}
