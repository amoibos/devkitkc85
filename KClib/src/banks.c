#include <string.h>
#include "kc_video.h"

#define M049_TYPE   0x74
#define WINDOW_ON   0x41            /* active, at 4000h, segment 0 */
#define RAM4_SLOT   0x04            /* internal RAM at 4000h, /4 only */

unsigned char kc_mod_type(unsigned char slot);
unsigned char kc_mod_get(unsigned char slot);
void kc_mod_set(unsigned char slot, unsigned char control);

unsigned char kc_bank_slot;
unsigned char kc_bank_cur;          /* bank in the window */
static unsigned char ram4_before;

/* CAOS keeps the control bytes in video memory, so switch in the IRM. */
unsigned char KC_openBanks(void)
{
    unsigned char slot = 0x08;

    if (kc_mod_type(slot) != M049_TYPE) {
        slot = 0x0C;
        if (kc_mod_type(slot) != M049_TYPE)
            return 0;
    }
    kc_bank_slot = slot;
    kc_irm_on();
    if (KC_getModel() == KC_MODEL_4) {
        ram4_before = kc_mod_get(RAM4_SLOT);
        kc_mod_set(RAM4_SLOT, 0);
    }
    kc_mod_set(slot, WINDOW_ON);
    kc_bank_cur = 0;
    kc_irm_off();
    return slot;
}

void KC_closeBanks(void)
{
    if (!kc_bank_slot)
        return;
    kc_irm_on();
    kc_mod_set(kc_bank_slot, 0);
    if (KC_getModel() == KC_MODEL_4)
        kc_mod_set(RAM4_SLOT, ram4_before);
    kc_irm_off();
    kc_bank_slot = 0;
}

void KC_bankCopy(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length)
{
    unsigned char *to = dst;

    while (length) {
        unsigned int part = KC_BANK_SIZE - offset;
        if (part > length)
            part = length;
        KC_setBank(bank);
        memcpy(to, KC_BANK_WINDOW + offset, part);
        to += part;
        length -= part;
        offset = 0;
        ++bank;
    }
}
