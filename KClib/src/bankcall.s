;; Code in ROM banks: get_bank/set_bank for the trampoline
;; ___sdcc_bcall_ehl from the SDCC library (__banked functions).
        .module bankcall
        .globl  get_bank, set_bank
        .globl  _KC_setBank, _kc_bank_cur

        .area   _CODE
get_bank:                               ; A = bank in the window
        ld      a, (_kc_bank_cur)
        ret

set_bank:                               ; A = bank, all registers are preserved
        push    af
        push    bc
        push    de
        call    _KC_setBank
        pop     de
        pop     bc
        pop     af
        ret
