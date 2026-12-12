;; Interrupt-Huelle. CAOS-Interruptroutinen brauchen IX = 01F0h, SDCC nutzt IX
;; als Rahmenzeiger. Jeder belegte Vektor 01E2h-01EEh (PIO und CTC) wird auf
;; eine Huelle umgelegt, die IX setzt und dann die CAOS-Routine ruft.
        .module irq
        .globl  kc_irq_install, kc_irq_remove

        VECTORS = 0x01E2
        COUNT   = 7
        STUBLEN = 12
        CALLARG = 7                     ; Lage der Zieladresse in der Huelle

        .area   _CODE
kc_irq_install:
        di
        ld      hl, #VECTORS
        ld      de, #stub0
        ld      b, #COUNT
install_loop:
        push    bc
        ld      c, (hl)
        inc     hl
        ld      b, (hl)                 ; BC = CAOS-Routine
        ld      a, b
        or      a, c
        jr      Z, install_next         ; leerer Vektor bleibt leer
        ld      (hl), d
        dec     hl
        ld      (hl), e                 ; Vektor zeigt auf die Huelle
        inc     hl
install_next:
        inc     hl
        push    hl
        ld      hl, #CALLARG
        add     hl, de
        ld      (hl), c
        inc     hl
        ld      (hl), b
        ld      hl, #STUBLEN
        add     hl, de
        ex      de, hl
        pop     hl
        pop     bc
        djnz    install_loop
        ei
        ret

kc_irq_remove:
        di
        ld      hl, #VECTORS
        ld      de, #stub0 + CALLARG
        ld      b, #COUNT
remove_loop:
        push    bc
        ld      a, (de)
        ld      c, a
        inc     de
        ld      a, (de)
        ld      b, a                    ; BC = gemerkte CAOS-Routine
        or      a, c
        jr      Z, remove_next
        ld      (hl), c
        inc     hl
        ld      (hl), b
        dec     hl
remove_next:
        inc     hl
        inc     hl
        ex      de, hl
        ld      bc, #STUBLEN - 1
        add     hl, bc
        ex      de, hl
        pop     bc
        djnz    remove_loop
        ei
        ret

stub0:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub1:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub2:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub3:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub4:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub5:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
stub6:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; Adresse wird beim Start eingesetzt
        pop     ix
        ret                             ; RETI hat schon die CAOS-Routine ausgefuehrt
