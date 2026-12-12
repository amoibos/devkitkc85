;; Aufrufe in CAOS. CAOS erwartet IX = 01F0h, SDCC nutzt IX selbst.
        .module caos
        .globl  _KC_putchar

        .area   _CODE
;; void KC_putchar(char c);   c in A (sdcccall 1)
_KC_putchar:
        push    ix
        ld      ix, #0x01F0
        call    0xF003                  ; Programmverteiler PV1
        .db     0x00                    ; CRT: Zeichen in A ausgeben
        pop     ix
        ret
