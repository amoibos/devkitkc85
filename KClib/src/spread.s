        .module spread
        .globl  _kc_spread

        .area   _CODE

;; void kc_spread(unsigned char *p, unsigned int n);   n >= 2
;; fuellt p[1..n-1] mit dem Wert aus p[0]
_kc_spread:
        ld      b, d
        ld      c, e
        dec     bc
        ld      d, h
        ld      e, l
        inc     de
        ldir
        ret
