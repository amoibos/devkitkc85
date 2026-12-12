;; Innere Schleife von KC_line fuer Linien ganz im Bild. Die Adresse wird
;; fortgeschrieben. Werte setzt line.c, der IRM ist eingeblendet.
;; HL = Adresse, C = Maske, DE = Fehlerwert, B = Zaehler.
;; Der Code liegt im RAM und wird vor jeder Linie angepasst.
        .module line_asm
        .globl  _kc_line_run, kc_address
        .globl  _kc_model, _kc_plot_keep, _kc_plot_flip
        .globl  _kc_line_major, _kc_line_minor
        .globl  _kc_line_column, _kc_line_y, _kc_line_mask
        .globl  _kc_line_left, _kc_line_up, _kc_line_steep

        .area   _DATA
pages:  .ds     1                       ; Zaehler, oberes Byte

        .area   _CODE
_kc_line_run:
        ;; Zeichenart: ODER C / XOR C oder NOP
        ld      a, (_kc_plot_keep)
        or      a, a
        ld      a, #0xB1                ; or c
        jr      Z, set_or
        xor     a, a
set_or:
        ld      (op_or), a
        ld      a, (_kc_plot_flip)
        and     a, #0xA9                ; xor c
        ld      (op_xor), a

        ;; Konstanten in die Schleife eintragen
        ld      hl, (_kc_line_minor)
        ld      a, l
        ld      (sub_low + 1), a
        ld      a, h
        ld      (sub_high + 1), a
        ld      hl, (_kc_line_major)
        ld      a, l
        ld      (add_low + 1), a
        ld      a, h
        ld      (add_high + 1), a

        ;; Schrittroutinen: IX bleibt frei, DE = x-Schritt, HL = y-Schritt
        ld      a, (_kc_model)
        cp      a, #4
        jr      Z, model4
        ld      a, (_kc_line_left)
        or      a, a
        ld      de, #right23
        jr      Z, x23
        ld      de, #left23
x23:
        ld      a, (_kc_line_up)
        or      a, a
        ld      hl, #down23
        jr      Z, chosen
        ld      hl, #up23
        jr      chosen
model4:
        ld      a, (_kc_line_left)
        or      a, a
        ld      de, #right4
        jr      Z, x4
        ld      de, #left4
x4:
        ld      a, (_kc_line_up)
        or      a, a
        ld      hl, #down4
        jr      Z, chosen
        ld      hl, #up4
chosen:
        ld      a, (_kc_line_steep)
        or      a, a
        jr      Z, flat
        ex      de, hl                  ; DE = lange, HL = kurze Achse
flat:
        ld      (call_minor + 1), hl
        ld      (call_major + 1), de

        ;; major + 1 Pixel: B zaehlt unten, pages oben
        ld      hl, (_kc_line_major)
        ld      a, h
        inc     a
        ld      (pages), a
        ld      a, l
        inc     a
        ld      b, a
        jr      NZ, counted
        ld      a, h                    ; unteres Byte 0 heisst 256
        inc     a
        ld      (pages), a
counted:
        ld      a, (_kc_line_column)
        ld      d, a
        ld      a, (_kc_line_y)
        ld      e, a
        call    kc_address
        ld      a, (_kc_line_mask)
        ld      c, a
        ld      de, (_kc_line_major)    ; Fehlerwert = major / 2
        srl     d
        rr      e

pixel:
        ld      a, (hl)
op_or:
        or      a, c
op_xor:
        xor     a, c
        ld      (hl), a
call_major:
        call    0
        ld      a, e
sub_low:
        sub     a, #0
        ld      e, a
        ld      a, d
sub_high:
        sbc     a, #0
        ld      d, a
        jr      NC, next
        ld      a, e
add_low:
        add     a, #0
        ld      e, a
        ld      a, d
add_high:
        adc     a, #0
        ld      d, a
call_minor:
        call    0
next:
        djnz    pixel
        ld      a, (pages)
        dec     a
        ld      (pages), a
        jr      NZ, pixel
        ret

;; KC85/4: H = 80h + Spalte, L = Zeile
right4:
        rrc     c
        ret     NC
        inc     h
        ret
left4:
        rlc     c
        ret     NC
        dec     h
        ret
down4:
        inc     l
        ret
up4:
        dec     l
        ret

;; KC85/2, /3: innerhalb von vier Zeilen und eines Blocks nur weiterzaehlen,
;; sonst die Adresse neu berechnen
right23:
        rrc     c
        ret     NC
        inc     hl
        ld      a, (_kc_line_column)
        inc     a
        ld      (_kc_line_column), a
        cp      a, #32
        ret     NZ
        jr      recompute
left23:
        rlc     c
        ret     NC
        dec     hl
        ld      a, (_kc_line_column)
        dec     a
        ld      (_kc_line_column), a
        cp      a, #31
        ret     NZ
        jr      recompute
down23:
        ld      a, (_kc_line_y)
        inc     a
        ld      (_kc_line_y), a
        and     a, #3
        jr      Z, recompute
        ld      a, l
        add     a, #0x80
        ld      l, a
        ret     NC
        inc     h
        ret
up23:
        ld      a, (_kc_line_y)
        dec     a
        ld      (_kc_line_y), a
        and     a, #3
        cp      a, #3
        jr      Z, recompute
        ld      a, l
        sub     a, #0x80
        ld      l, a
        ret     NC
        dec     h
        ret
recompute:
        push    bc
        push    de
        ld      a, (_kc_line_column)
        ld      d, a
        ld      a, (_kc_line_y)
        ld      e, a
        call    kc_address
        pop     de
        pop     bc
        ret
