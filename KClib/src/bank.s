;; Segmentiertes ROM-Modul (M049): Zugriffe auf die Modulsteuerung
        .module bank
        .globl  _KC_setBank
        .globl  _kc_mod_type, _kc_mod_get, _kc_mod_set
        .globl  _kc_bank_slot, _kc_bank_cur

        .area   _CODE
;; void KC_setBank(unsigned char bank);   bank in A
;; Direkt an Port 80h: schnell, aber an der CAOS-Kopie vorbei.
_KC_setBank:
        ld      (_kc_bank_cur), a       ; fuer das Trampolin
        add     a, a                    ; Segment steht in Bit 1..5
        or      a, #0x41                ; aktiv, Basis 4000h
        ld      e, a
        ld      a, (_kc_bank_slot)
        ld      b, a
        ld      c, #0x80
        out     (c), e
        ret

;; unsigned char kc_mod_type(unsigned char slot);   Strukturbyte
_kc_mod_type:
        ld      b, a
        ld      c, #0x80
        in      a, (c)
        ret

;; unsigned char kc_mod_get(unsigned char slot);    Steuerbyte laut CAOS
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
