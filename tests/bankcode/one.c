#pragma codeseg CODE_1
#include <KClib.h>
#include "build/data.h"
#include "test.h"

unsigned int first(unsigned char a, unsigned int b) __banked
{
    unsigned char text[6];
    unsigned int r;

    ++calls;
    r = second(resident_sum(a, b), 3000, 5);      /* other bank */
    /* after returning bank 1 is back: read data from the ROM */
    KC_bankRead(text, DATA_BANK, DATA_OFFSET, sizeof text);
    if (text[0] != 'R' || text[4] != 'A')
        return 0;
    return third(r);                              /* bank 1 calls bank 1 */
}

unsigned int third(unsigned int a) __banked
{
    ++calls;
    return a + 230;
}
