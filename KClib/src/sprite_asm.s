;; XOR output of a sprite, line by line. sprite.c sets the values.
        .module sprite_asm
        .globl  _kc_sprite_run
        .globl  _kc_model, _kc_pixel_left, _kc_pixel_right
        .globl  _kc_spr_data, _kc_spr_width, _kc_spr_height
        .globl  _kc_spr_column, _kc_spr_y, _kc_spr_shift, _kc_spr_visible

        .area   _DATA
row:    .ds     5                       ; one shifted line

        .area   _CODE
_kc_sprite_run:
next_row:
        ;; fetch the line and append a zero byte
        ld      hl, (_kc_spr_data)
        ld      de, #row
        ld      a, (_kc_spr_width)
        ld      c, a
        ld      b, #0
        ldir
        xor     a, a
        ld      (de), a
        ld      (_kc_spr_data), hl

        ;; shift right by x & 7 pixels
        ld      a, (_kc_spr_shift)
        or      a, a
        jr      Z, shifted
        ld      c, a
shift_pixel:
        ld      hl, #row
        ld      a, (_kc_spr_width)
        ld      b, a                    ; width + 1 Bytes
        srl     (hl)
shift_byte:
        inc     hl
        rr      (hl)
        djnz    shift_byte
        dec     c
        jr      NZ, shift_pixel
shifted:
        ld      de, #row
        ld      a, (_kc_spr_visible)
        ld      b, a
        di
        in      a, (0x88)
        push    af
        set     2, a                    ; switch in the IRM
        out     (0x88), a
        ld      a, (_kc_model)
        cp      a, #4
        jr      NZ, rows23

        ;; /4: column in the high byte, line in the low byte
        ld      a, (_kc_spr_column)
        add     a, #0x80
        ld      h, a
        ld      a, (_kc_spr_y)
        ld      l, a
put4:
        ld      a, (de)
        xor     a, (hl)
        ld      (hl), a
        inc     de
        inc     h
        djnz    put4
        jr      row_done

rows23:
        ld      a, (_kc_spr_column)
        ld      c, a                    ; C = current column
        cp      a, #32
        jr      NC, start_right
        ld      hl, #_kc_pixel_left
        call    line_address
        jr      add_column
start_right:
        ld      hl, #_kc_pixel_right
        call    line_address
        ld      a, c
        sub     a, #32
        jr      add_a
add_column:
        ld      a, c
add_a:
        add     a, l
        ld      l, a
        jr      NC, put23
        inc     h
put23:
        ld      a, (de)
        xor     a, (hl)
        ld      (hl), a
        inc     de
        inc     hl
        inc     c
        ld      a, c
        cp      a, #32                  ; change to the right block
        jr      NZ, no_wrap
        ld      hl, #_kc_pixel_right
        call    line_address
no_wrap:
        djnz    put23

row_done:
        pop     af
        out     (0x88), a               ; IRM as before
        ei
        ld      hl, #_kc_spr_y
        inc     (hl)
        ld      hl, #_kc_spr_height
        dec     (hl)
        jp      NZ, next_row
        ret

;; HL = table of the cell rows; result HL = start of the pixel line
;; _kc_spr_y. Changes A.
line_address:
        push    de
        ld      a, (_kc_spr_y)
        rrca
        rrca
        and     a, #0x3E                ; (y / 8) * 2
        ld      e, a
        ld      d, #0
        add     hl, de
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ex      de, hl
        ld      a, (_kc_spr_y)
        ld      de, #0x80
        bit     0, a
        jr      Z, no_bit0
        add     hl, de
no_bit0:
        bit     1, a
        jr      Z, no_bit1
        inc     h
no_bit1:
        bit     2, a
        jr      Z, no_bit2
        ld      e, #0x20
        add     hl, de
no_bit2:
        pop     de
        ret
