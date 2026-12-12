;; Datenquelle: der Pico an den Ports 40h (Kommando/Status) und 41h (Daten)
        .module port
        .globl  pk_cmd, pk_byte

        PORT_CMD  = 0x40
        PORT_DATA = 0x41
        BUSY  = 0                       ; Statusbits
        READY = 1
        ERROR = 7

        .area   _CODE
;; A = Kommando, C = Parameter. Carry = Fehler oder keine Antwort.
pk_cmd:
        push    bc
        push    de
        ld      b, a
        ld      a, c
        out     (PORT_DATA), a
        ld      a, b
        out     (PORT_CMD), a
        ld      de, #0                  ; Zeitgrenze, einige Sekunden
        ld      b, #4
wait:
        in      a, (PORT_CMD)
        bit     BUSY, a
        jr      Z, done
        dec     de
        ld      a, d
        or      e
        jr      NZ, wait
        djnz    wait
        jr      failed
done:
        bit     ERROR, a                ; fehlender Pico liest als FFh = busy
        jr      NZ, failed
        or      a
        pop     de
        pop     bc
        ret
failed:
        scf
        pop     de
        pop     bc
        ret

;; A = naechstes Byte
pk_byte:
        in      a, (PORT_CMD)
        bit     READY, a
        jr      Z, pk_byte
        in      a, (PORT_DATA)
        ret
