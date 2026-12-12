;; Ein Pixel setzen, loeschen oder umdrehen. Der IRM ist eingeblendet.
        .module plot_asm
        .globl  _kc_pset, _kc_plot_keep, _kc_plot_flip, kc_address
        .globl  _kc_model, _kc_pixel_left, _kc_pixel_right

        .area   _DATA
;; neu = (alt ODER (Maske UND NICHT keep)) XOR (Maske UND flip)
_kc_plot_keep:  .ds     1
_kc_plot_flip:  .ds     1

        .area   _CODE
masks:  .db     0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01

;; void kc_pset(unsigned int x, unsigned int y);  HL = x, E = y
_kc_pset:
        ld      a, h                    ; x >= 320 entfaellt
        or      a, a
        jr      Z, inside
        dec     a
        ret     NZ
        ld      a, l
        cp      a, #64
        ret     NC
inside:
        ld      a, l
        and     a, #7
        ld      c, a
        ld      b, #0
        srl     h                       ; L = x / 8
        rr      l
        srl     l
        srl     l
        ld      d, l                    ; D = Spalte
        ld      hl, #masks
        add     hl, bc
        ld      b, (hl)                 ; B = Maske
        call    kc_address
apply:
        ld      a, (_kc_plot_keep)
        cpl
        and     a, b
        ld      c, a
        ld      a, (_kc_plot_flip)
        and     a, b
        ld      b, a
        ld      a, (hl)
        or      a, c
        xor     a, b
        ld      (hl), a
        ret

;; HL = Adresse des Pixelbytes zu Spalte D und Zeile E.
;; Veraendert A, C, DE; B bleibt.
kc_address:
        ld      a, (_kc_model)
        cp      a, #4
        jr      NZ, address23

        ;; /4: Spalte im High-Byte, Zeile im Low-Byte
        ld      a, d
        add     a, #0x80
        ld      h, a
        ld      l, e
        ret

        ;; /2, /3: Anfang der Zellenzeile aus der Tabelle, dann Zeile 0..7
address23:
        ld      a, d
        cp      a, #32
        jr      NC, right
        ld      hl, #_kc_pixel_left
        jr      lookup
right:
        sub     a, #32
        ld      d, a
        ld      hl, #_kc_pixel_right
lookup:
        ld      a, e
        rrca
        rrca
        and     a, #0x3E                ; (y / 8) * 2
        add     a, l
        ld      l, a
        jr      NC, entry
        inc     h
entry:
        ld      a, (hl)
        inc     hl
        ld      h, (hl)
        ld      l, a
        ld      a, e                    ; Zeile in der Zelle:
        and     a, #0x01                ; Bit 0 -> +80h
        rrca
        ld      c, a
        ld      a, e
        and     a, #0x04                ; Bit 2 -> +20h
        add     a, a
        add     a, a
        add     a, a
        or      a, c
        or      a, d                    ; Spalte (< 32)
        ld      c, a
        ld      a, e
        and     a, #0x02                ; Bit 1 -> +100h
        rrca
        ld      d, a
        ld      e, c
        add     hl, de
        ret
