;; void KC_print(unsigned char x, unsigned char y, const char *text);
;; sdcccall 1: x in A, y in L, text on the stack (removed here).
;; Characters 20h..5Fh from the CAOS character set, a..z become upper case.
        .module text
        .globl  _KC_print, _kc_irm_on, _kc_irm_off, _kc_blit4, _kc_blit23
        .globl  _kc_model, _kc_font, _kc_pixel_left, _kc_pixel_right

        .area   _CODE
;; x in A, y in L, text on the stack
_KC_print:
        ld      b, a
        ld      c, l
        pop     hl
        pop     de
        push    hl
        ld      a, c
        cp      a, #32
        ret     NC
        ld      a, b
        cp      a, #40
        ret     NC
        push    bc
        push    de
        call    _kc_irm_on
        pop     de
        pop     bc
char:
        ld      a, (de)
        or      a, a
        jp      Z, _kc_irm_off
        inc     de
        push    de
        cp      a, #'a'
        jr      C, upper
        cp      a, #'z' + 1
        jr      NC, upper
        sub     a, #0x20
upper:
        sub     a, #0x20
        cp      a, #0x40
        jr      C, known
        xor     a, a
known:
        ld      l, a
        ld      h, #0
        add     hl, hl
        add     hl, hl
        add     hl, hl
        ld      de, (_kc_font)
        add     hl, de
        ex      de, hl                  ; DE = character pattern
        push    bc
        ld      a, (_kc_model)
        cp      a, #4
        jr      NZ, model23
        ld      a, b
        add     a, #0x80
        ld      h, a
        ld      a, c
        add     a, a
        add     a, a
        add     a, a
        ld      l, a
        call    _kc_blit4
        jr      drawn
model23:
        ld      hl, #_kc_pixel_left
        ld      a, b
        cp      a, #32
        jr      C, lookup
        sub     a, #32
        ld      b, a
        ld      hl, #_kc_pixel_right
lookup:
        ld      a, c
        add     a, a
        add     a, l
        ld      l, a
        jr      NC, same
        inc     h
same:
        ld      a, (hl)
        inc     hl
        ld      h, (hl)
        ld      l, a
        ld      c, b
        ld      b, #0
        add     hl, bc
        call    _kc_blit23
drawn:
        pop     bc
        pop     de
        inc     b
        ld      a, b
        cp      a, #40
        jr      C, char
        jp      _kc_irm_off
