;; Segmented ROM module (M049): access to the module control
        .module bank
        .globl  _KC_setBank
        .globl  _kc_mod_type, _kc_mod_get, _kc_mod_set
        .globl  _kc_bank_slot, _kc_bank_cur

        .area   _CODE
;; void KC_setBank(unsigned char bank);   bank in A
;; Directly to port 80h: fast, but bypasses the CAOS copy.
_KC_setBank:
        ld      (_kc_bank_cur), a       ; for the trampoline
        add     a, a                    ; segment is in bits 1..5
        or      a, #0x41                ; active, base 4000h
        ld      e, a
        ld      a, (_kc_bank_slot)
        ld      b, a
        ld      c, #0x80
        out     (c), e
        ret

;; unsigned char kc_mod_type(unsigned char slot);   structure byte
_kc_mod_type:
        ld      b, a
        ld      c, #0x80
        in      a, (c)
        ret

;; unsigned char kc_mod_get(unsigned char slot);    control byte as CAOS has it
_kc_mod_get:
        push    ix
        ld      ix, #0x01F0
        ld      l, a
        ld      a, #1
        call    0xF003
        .db     0x26                    ; MODU
        ld      a, d
        pop     ix
        ret

;; void kc_mod_set(unsigned char slot, unsigned char control);
_kc_mod_set:
        push    ix
        ld      ix, #0x01F0
        ld      d, l
        ld      l, a
        ld      a, #2
        call    0xF003
        .db     0x26
        pop     ix
        ret
