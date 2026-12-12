;; Schnelle Schreibroutinen fuer den Bildspeicher (sdcccall 1: HL, DE).
;; Der Aufrufer hat den IRM bereits eingeblendet.
        .module blit
        .globl  _kc_blit4, _kc_blit23

        .area   _CODE

;; void kc_blit4(unsigned char *dst, const unsigned char *bits);
;; KC85/4: die 8 Zeilen einer Zelle liegen hintereinander
_kc_blit4:
        ex      de, hl
        .rept   8
        ldi
        .endm
        ret

;; void kc_blit23(unsigned char *dst, const unsigned char *bits);
;; KC85/2, /3: Zeilen 0..3 im Abstand 80h, Zeilen 4..7 ebenso ab dst+20h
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
