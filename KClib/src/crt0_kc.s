;; Start-up code for KC85/2-4. Has to be linked as the first file.
;; The menu word itself is in the file menu.s of the program.
        .module crt0_kc
        .globl  _main
        .globl  l__DATA, s__DATA
        .globl  l__INITIALIZER, s__INITIALIZER, s__INITIALIZED
        .globl  kc_start
        .globl  _kc_pages_used
        .globl  kc_irq_install, kc_irq_remove

        STACK_TOP = 0x4000              ; end of the 16 KB RAM

        ;; order of the areas in memory
        .area   _CODE
        .area   _HOME
        .area   _INITIALIZER
        .area   _GSINIT
        .area   _GSFINAL
        .area   _DATA
        .area   _INITIALIZED
        .area   _BSS

        .area   _CODE
kc_start:
        ld      (saved_sp), sp          ; remember the CAOS stack
        ld      sp, #STACK_TOP
        push    ix                      ; CAOS needs IX
        in      a, (0x89)               ; remember the previous volume
        ld      (saved_89), a
        ld      a, (0x01F1)             ; /4: previous screen pages
        ld      (saved_84), a
        xor     a, a
        ld      (_kc_pages_used), a
        call    gsinit
        call    kc_irq_install
        call    _main
        ;; The last key must not end up in the CAOS input:
        ;; wait for the release (01FDh = 0), then clear the message.
release:
        ld      a, (0x01FD)
        or      a, a
        jr      NZ, release
        ld      hl, #0x01F8
        res     0, (hl)
        call    kc_irq_remove
        ld      a, #0x03                ; switch off both sound channels
        out     (0x8C), a
        out     (0x8D), a
        di                              ; restore the volume,
        ld      a, (saved_89)           ; keep bits 5..7 of port 89h
        and     a, #0x1F
        ld      c, a
        in      a, (0x89)
        and     a, #0xE0
        or      a, c
        out     (0x89), a
        ei
        ld      a, (_kc_pages_used)     ; only set on the /4
        or      a, a
        jr      Z, pages_done
        di
        ld      a, (saved_84)
        and     a, #0x05                ; displayed and accessed page
        ld      b, a
        ld      a, (0x01F1)
        and     a, #0xFA
        or      a, b
        ld      (0x01F1), a
        out     (0x84), a
        ei
pages_done:
        pop     ix
        ld      sp, (saved_sp)
        ret                             ; back to the CAOS menu

;; deliberately not in _DATA, because gsinit clears _DATA
saved_sp:
        .dw     0
saved_89:
        .db     0
saved_84:
        .db     0
_kc_pages_used:
        .db     0

        .area   _GSINIT
gsinit:
        ld      bc, #l__DATA            ; clear uninitialised variables
        ld      hl, #s__DATA
clear_loop:
        ld      a, b
        or      a, c
        jr      Z, copy_init
        ld      (hl), #0
        inc     hl
        dec     bc
        jr      clear_loop
copy_init:
        ld      bc, #l__INITIALIZER     ; copy initial values
        ld      a, b
        or      a, c
        jr      Z, init_done
        ld      de, #s__INITIALIZED
        ld      hl, #s__INITIALIZER
        ldir
init_done:

        .area   _GSFINAL
        ret
