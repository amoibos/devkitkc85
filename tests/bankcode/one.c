#pragma codeseg CODE_1
#include <KClib.h>
#include "build/data.h"
#include "test.h"

unsigned int first(unsigned char a, unsigned int b) __banked
{
    unsigned char text[6];
    unsigned int r;

    ++calls;
    r = second(resident_sum(a, b), 3000, 5);      /* andere Bank */
    /* nach der Rueckkehr ist wieder Bank 1 da: Daten aus dem ROM lesen */
    KC_bankRead(text, DATA_BANK, DATA_OFFSET, sizeof text);
    if (text[0] != 'D' || text[4] != 'N')
        return 0;
    return third(r);                              /* Bank 1 ruft Bank 1 */
}

unsigned int third(unsigned int a) __banked
{
    ++calls;
    return a + 230;
}
