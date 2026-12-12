        .module settile
        .globl  _kc_blit4, _kc_blit23

        .area   _CODE

;; void KC_setTile(unsigned char x, unsigned char y, unsigned char tile);
;; sdcccall 1: x in A, y in L, tile als 1 Byte auf dem Stack (hier abraeumen).
;; Setzt freigegebene Interrupts voraus und sperrt sie waehrend des Schreibens.
        .globl  _KC_setTile
        .globl  _kc_model, _kc_blocks, _kc_pixel_left, _kc_pixel_right

        BLOCKS = 4                      ; wie KC_TILE_BLOCKS

_KC_setTile:
        ld      c, a                    ; C = x
        ld      b, l                    ; B = y
        pop     hl                      ; Ruecksprungadresse
        dec     sp
        pop     af                      ; A = tile
        push    hl
        ld      e, a
        ld      a, c
        cp      a, #40
        ret     NC
        ld      a, b
        cp      a, #32
        ret     NC

        ;; Block suchen; Eintrag: Zeiger (2), first, count
        ld      hl, #_kc_blocks
        ld      d, #BLOCKS
find:
        inc     hl
        inc     hl
        ld      a, e
        sub     a, (hl)                 ; A = tile - first
        inc     hl
        jr      C, next
        cp      a, (hl)                 ; Carry: innerhalb von count
        jr      C, found
next:
        inc     hl
        dec     d
        jr      NZ, find
        ret                             ; unbekannte Kachel

found:
        dec     hl
        dec     hl
        dec     hl
        ld      e, (hl)
        inc     hl
        ld      d, (hl)                 ; DE = Anfang des Blocks
        ld      l, a
        ld      h, #0
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, de
        ex      de, hl                  ; DE = Muster der Kachel

        ld      a, (_kc_model)
        cp      a, #4
        jr      NZ, model23

        ld      a, c                    ; /4: HL = 8000h + x*256 + y*8
        add     a, #0x80
        ld      h, a
        ld      a, b
        add     a, a
        add     a, a
        add     a, a
        ld      l, a
        di
        in      a, (0x88)
        push    af
        set     2, a                    ; IRM einblenden
        out     (0x88), a
        call    _kc_blit4
        jr      done

model23:                                ; HL = Zeilentabelle[y] + Spalte
        ld      hl, #_kc_pixel_left
        ld      a, c
        cp      a, #32
        jr      C, lookup
        sub     a, #32
        ld      c, a
        ld      hl, #_kc_pixel_right
lookup:
        ld      a, b
        add     a, a
        add     a, l
        ld      l, a
        jr      NC, same_page
        inc     h
same_page:
        ld      a, (hl)
        inc     hl
        ld      h, (hl)
        ld      l, a
        ld      b, #0
        add     hl, bc
        di
        in      a, (0x88)
        push    af
        set     2, a
        out     (0x88), a
        call    _kc_blit23
done:
        pop     af
        out     (0x88), a               ; IRM wie vorher
        ei
        ret
