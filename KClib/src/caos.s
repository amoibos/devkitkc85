;; Calls into CAOS. CAOS expects IX = 01F0h, SDCC uses IX itself.
        .module caos
        .globl  _KC_putchar

        .area   _CODE
;; void KC_putchar(char c);   c in A (sdcccall 1)
_KC_putchar:
        push    ix
        ld      ix, #0x01F0
        call    0xF003                  ; program distributor PV1
        .db     0x00                    ; CRT: print the character in A
        pop     ix
        ret
