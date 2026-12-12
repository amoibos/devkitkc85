;; Code in ROM-Baenken: get_bank/set_bank fuer das Trampolin
;; ___sdcc_bcall_ehl aus der SDCC-Bibliothek (__banked-Funktionen).
        .module bankcall
        .globl  get_bank, set_bank
        .globl  _KC_setBank, _kc_bank_cur

        .area   _CODE
get_bank:                               ; A = Bank im Fenster
        ld      a, (_kc_bank_cur)
        ret

set_bank:                               ; A = Bank, alle Register bleiben
        push    af
        push    bc
        push    de
        call    _KC_setBank
        pop     de
        pop     bc
        pop     af
        ret
