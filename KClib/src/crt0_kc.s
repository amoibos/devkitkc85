;; Startcode fuer KC85/2-4. Muss als erste Datei gelinkt werden.
;; Das Menuewort selbst liegt in der Datei menu.s des Programms.
        .module crt0_kc
        .globl  _main
        .globl  l__DATA, s__DATA
        .globl  l__INITIALIZER, s__INITIALIZER, s__INITIALIZED
        .globl  kc_start
        .globl  _kc_pages_used
        .globl  kc_irq_install, kc_irq_remove

        STACK_TOP = 0x4000              ; Ende des 16-KByte-RAMs

        ;; Reihenfolge der Bereiche im Speicher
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
        ld      (saved_sp), sp          ; Stack von CAOS merken
        ld      sp, #STACK_TOP
        push    ix                      ; CAOS braucht IX
        in      a, (0x89)               ; Lautstaerke von vorher merken
        ld      (saved_89), a
        ld      a, (0x01F1)             ; /4: Bildseiten von vorher
        ld      (saved_84), a
        xor     a, a
        ld      (_kc_pages_used), a
        call    gsinit
        call    kc_irq_install
        call    _main
        ;; Die letzte Taste soll nicht in der CAOS-Eingabe landen:
        ;; Loslassen abwarten (01FDh = 0), dann die Meldung loeschen.
release:
        ld      a, (0x01FD)
        or      a, a
        jr      NZ, release
        ld      hl, #0x01F8
        res     0, (hl)
        call    kc_irq_remove
        ld      a, #0x03                ; beide Tonkanaele abschalten
        out     (0x8C), a
        out     (0x8D), a
        di                              ; Lautstaerke wiederherstellen,
        ld      a, (saved_89)           ; Bits 5..7 von Port 89h behalten
        and     a, #0x1F
        ld      c, a
        in      a, (0x89)
        and     a, #0xE0
        or      a, c
        out     (0x89), a
        ei
        ld      a, (_kc_pages_used)     ; nur gesetzt auf dem /4
        or      a, a
        jr      Z, pages_done
        di
        ld      a, (saved_84)
        and     a, #0x05                ; Anzeige- und Zugriffsseite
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
        ret                             ; zurueck ins CAOS-Menue

;; liegt bewusst nicht in _DATA, denn gsinit loescht _DATA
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
        ld      bc, #l__DATA            ; uninitialisierte Variablen loeschen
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
        ld      bc, #l__INITIALIZER     ; Startwerte kopieren
        ld      a, b
        or      a, c
        jr      Z, init_done
        ld      de, #s__INITIALIZED
        ld      hl, #s__INITIALIZER
        ldir
init_done:

        .area   _GSFINAL
        ret
