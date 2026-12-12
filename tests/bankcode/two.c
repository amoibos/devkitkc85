#pragma codeseg CODE_2
#include <KClib.h>
#include "test.h"

unsigned int second(unsigned int a, unsigned int b, unsigned char c) __banked
{
    ++calls;
    return a + b + c;                             /* 1007 + 3000 + 5 */
}
