;; Fast write routines for video memory (sdcccall 1: HL, DE).
;; The caller has already switched in the IRM.
        .module blit
        .globl  _kc_blit4, _kc_blit23

        .area   _CODE

;; void kc_blit4(unsigned char *dst, const unsigned char *bits);
;; KC85/4: the 8 lines of a cell are consecutive
_kc_blit4:
        ex      de, hl
        .rept   8
        ldi
        .endm
        ret

;; void kc_blit23(unsigned char *dst, const unsigned char *bits);
;; KC85/2, /3: lines 0..3 are 80h apart, lines 4..7 likewise from dst+20h
_kc_blit23:
        ld      bc, #0x80
        .rept   4
        ld      a, (de)
        ld      (hl), a
        inc     de
        add     hl, bc
        .endm
        ld      bc, #0x20 - 0x200
        add     hl, bc
        ld      bc, #0x80
        .rept   3
        ld      a, (de)
        ld      (hl), a
        inc     de
        add     hl, bc
        .endm
        ld      a, (de)
        ld      (hl), a
        ret
