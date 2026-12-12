/* Code in two ROM banks: calls there and back, arguments, return values and
   data access from within a bank. 0x3E00 = 0xA5 if everything is right. */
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
        KC_print(1, 1, "NO M049");
        KC_waitKey();
        return;
    }
    value = first(7, 1000);
    KC_print(1, 1, value == 4242 && calls == 3 ? "CODE BANKS OK" : "ERROR");
    RESULT = value == 4242 && calls == 3 ? 0xA5 : 1;
    KC_waitKey();
    KC_closeBanks();
}
