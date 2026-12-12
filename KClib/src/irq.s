;; Interrupt wrapper. CAOS interrupt routines need IX = 01F0h, SDCC uses IX
;; as frame pointer. Every used vector 01E2h-01EEh (PIO and CTC) is redirected
;; to a wrapper that sets IX and then calls the CAOS routine.
        .module irq
        .globl  kc_irq_install, kc_irq_remove

        VECTORS = 0x01E2
        COUNT   = 7
        STUBLEN = 12
        CALLARG = 7                     ; position of the target address in the wrapper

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
        ld      b, (hl)                 ; BC = CAOS routine
        ld      a, b
        or      a, c
        jr      Z, install_next         ; an empty vector stays empty
        ld      (hl), d
        dec     hl
        ld      (hl), e                 ; vector points to the wrapper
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
        ld      b, a                    ; BC = remembered CAOS routine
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
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub1:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub2:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub3:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub4:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub5:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
stub6:
        push    ix
        ld      ix, #0x01F0
        call    0                       ; the address is filled in at start
        pop     ix
        ret                             ; the CAOS routine has already executed RETI
