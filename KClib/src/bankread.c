#include "KClib.h"

extern unsigned char kc_bank_cur;

void KC_bankRead(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length)
{
    unsigned char old = kc_bank_cur;

    KC_bankCopy(dst, bank, offset, length);
    KC_setBank(old);
}
