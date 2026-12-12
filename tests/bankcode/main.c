/* Code in zwei ROM-Baenken: Aufrufe hin und zurueck, Argumente, Rueckgabe
   und Datenzugriff aus einer Bank heraus. 0x3E00 = 0xA5, wenn alles stimmt. */
#include <KClib.h>
#include "build/data.h"
#include "test.h"

#define RESULT (*(volatile unsigned char *)0x3E00)

unsigned char calls;

unsigned int resident_sum(unsigned char a, unsigned int b) { return a + b; }

void main(void)
{
    unsigned int value;

    KC_init();
    KC_clear(KC_COLOR(7, 1));
    if (!KC_openBanks()) {
        KC_print(1, 1, "KEIN M049");
        KC_waitKey();
        return;
    }
    value = first(7, 1000);
    KC_print(1, 1, value == 4242 && calls == 3 ? "CODE-BAENKE OK" : "FEHLER");
    RESULT = value == 4242 && calls == 3 ? 0xA5 : 1;
    KC_waitKey();
    KC_closeBanks();
}
