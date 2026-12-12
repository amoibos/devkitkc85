;; PICO-Lader: Modul-ROM auf C000h. Menuewort "PICO".
;; Die Datenquelle (pk_cmd, pk_byte) steckt in port.s oder in der Attrappe.
;;
;; Der Lader nutzt keine eigenen Variablen, nur Register und den CAOS-Stack.
;; IX bleibt unberuehrt (CAOS). Geladen wird nur nach 0200h..7FFFh, weil
;; ab 8000h beim Aufruf der Bildspeicher liegt.
        .module loader
        .globl  pk_cmd, pk_byte

        CMD_INFO = 1
        CMD_DIR  = 2
        CMD_OPEN = 3
        CMD_READ = 4
        CMD_MOUNT = 5

        RUN = 0x3F80            ; Platz fuer die Startroutine eines ROM-Images

        .area   _CODE
        .db     0x7F, 0x7F
        .ascii  "PICO"
        .db     0x01                    ; Aufruf mit eingeschaltetem IRM

start:
        ld      a, #CMD_INFO
        call    pk_cmd
        jp      C, no_module
        call    pk_byte
        cp      #'P
        jp      NZ, no_module
        call    pk_byte
        cp      #'K
        jp      NZ, no_module
        call    pk_byte                 ; Protokollversion
        cp      #1
        jp      NZ, no_module

        ld      c, #0                   ; C = Seite
show_page:
        ld      a, #CMD_DIR
        call    pk_cmd
        jp      C, io_error
        call    ostr
        .ascii  "PICO-LADER"
        .db     13, 10, 0
        call    pk_byte                 ; Anzahl Dateien insgesamt
        ld      d, a
        call    pk_byte                 ; Anzahl auf dieser Seite
        ld      e, a                    ; D = gesamt, E = auf der Seite
        or      a
        jr      Z, listed
        ld      b, #0                   ; B = Zeile
list_line:
        ld      a, b
        call    hexdigit
        call    putc
        ld      a, #0x20
        call    putc
        ld      l, #8
        call    put_field
        ld      a, #'.
        call    putc
        ld      l, #3
        call    put_field
        call    pk_byte                 ; Attribut, der Typ steht schon da
        call    newline
        inc     b
        ld      a, b
        cp      e
        jr      C, list_line
listed:
        call    ostr
        .ascii  "0-F LADEN  SPACE WEITER  ENTER ENDE"
        .db     13, 10, 0
wait_key:
        call    0xF003
        .db     0x04                    ; KBD, Zeichen in A
        cp      #13
        ret     Z
        cp      #3                      ; BRK
        ret     Z
        cp      #0x20
        jr      Z, next_page
        call    keyvalue
        jr      C, wait_key
        cp      e
        jr      NC, wait_key
        ld      b, a                    ; Index = Seite * 16 + Zeile
        ld      a, c
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        add     a, b
        jr      load_file
next_page:
        inc     c
        ld      a, c                    ; hinter der letzten Seite: Seite 0
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        cp      d
        jp      C, show_page
        ld      c, #0
        jp      show_page

;; A = Dateiindex
load_file:
        ld      c, a
        ld      a, #CMD_MOUNT           ; Antwort 0: kein ROM-Image
        call    pk_cmd
        jp      C, rom_error
        call    pk_byte
        or      a
        jp      NZ, start_image
        ld      a, #CMD_OPEN
        call    pk_cmd
        jp      C, io_error
        ;; KCC-Kopf, 128 Byte: [16] Anzahl Adressen, [17] Anfang, [19] Ende,
        ;; [21] Start
        ld      b, #16
        call    skip
        call    pk_byte
        ld      c, a                    ; C = Anzahl Adressen
        call    read_word               ; HL = Anfang
        push    hl
        call    read_word               ; HL = Ende + 1
        push    hl
        call    read_word               ; HL = Start
        ex      de, hl                  ; DE = Start
        ld      b, #128 - 23
        call    skip
        pop     hl                      ; Ende
        ex      (sp), hl                ; HL = Anfang, Stack: Ende
        ld      a, c
        cp      #3
        jr      NC, has_start
        ld      de, #0                  ; kein Selbststart
has_start:
        ex      de, hl                  ; DE = Anfang, HL = Start
        ex      (sp), hl                ; HL = Ende,   Stack: Start
        ;; Bereich pruefen: 0200h <= Anfang < Ende <= 8000h
        ld      a, d
        cp      #0x02
        jr      C, bad_range
        or      a
        sbc     hl, de                  ; HL = Laenge
        jr      C, bad_range
        jr      Z, bad_range
        ld      b, h
        ld      c, l                    ; BC = Laenge
        add     hl, de                  ; HL = Ende
        ld      a, h
        cp      #0x80
        jr      C, range_ok
        jr      NZ, bad_range
        ld      a, l
        or      a
        jr      NZ, bad_range
range_ok:
        ex      de, hl                  ; HL = Ziel
        ld      e, #0                   ; E = Rest im aktuellen Block
copy:
        ld      a, e
        or      a
        jr      NZ, in_block
        ld      a, #CMD_READ
        call    pk_cmd
        jr      C, io_error_pop
        ld      e, #128
in_block:
        call    pk_byte
        ld      (hl), a
        cp      (hl)                    ; ist dort ueberhaupt RAM?
        jr      NZ, no_ram
        inc     hl
        dec     e
        dec     bc
        ld      a, b
        or      c
        jr      NZ, copy

        pop     hl                      ; Startadresse
        call    ostr
        .ascii  "GELADEN"
        .db     13, 10, 0
        ld      a, h
        or      l
        ret     Z                       ; zurueck ins Menue
        jp      (hl)                    ; RET des Programms fuehrt ins Menue

bad_range:
        pop     hl
        call    ostr
        .ascii  "ADRESSBEREICH NICHT MOEGLICH"
        .db     13, 10, 0
        ret
no_ram:
        pop     hl
        call    ostr
        .ascii  "KEIN RAM AN DIESER ADRESSE"
        .db     13, 10, 0
        ret
io_error_pop:
        pop     hl
io_error:
        call    ostr
        .ascii  "LESEFEHLER"
        .db     13, 10, 0
        ret
no_module:
        call    ostr
        .ascii  "PICO ANTWORTET NICHT"
        .db     13, 10, 0
        ret

;; ---- ROM-Image starten ----
;; Es folgen Steckplatz und Adresse der Startroutine im Image. Umgeschaltet
;; wird aus dem RAM, weil dieses ROM dabei verschwindet.
start_image:
        call    pk_byte
        ld      c, a                    ; C = Steckplatz
        call    read_word
        push    hl                      ; Ziel fuer das RET in run_image
        push    bc
        ld      hl, #run_image
        ld      de, #RUN
        ld      bc, #run_end - run_image
        ldir
        pop     bc
        jp      RUN

run_image:                              ; verschiebbar
        push    bc
        ld      l, #4                   ; /4: interner RAM bei 4000h aus
        ld      d, #0
        ld      a, #2
        call    0xF003
        .db     0x26                    ; MODU
        pop     bc
        ld      l, c
        ld      d, #0x41                ; Segment 0 bei 4000h
        ld      a, #2
        call    0xF003
        .db     0x26
        ret                             ; in die Startroutine
run_end:

rom_error:
        call    ostr
        .ascii  "ROM-IMAGE NICHT LADBAR"
        .db     13, 10, 0
        ret

;; ---- Hilfsroutinen ----
read_word:                              ; HL = 16 Bit aus dem Datenstrom
        call    pk_byte
        ld      l, a
        call    pk_byte
        ld      h, a
        ret
skip:                                   ; B Bytes verwerfen
        call    pk_byte
        djnz    skip
        ret
put_field:                              ; L Zeichen aus dem Datenstrom zeigen
        push    hl
        call    pk_byte
        call    putc
        pop     hl
        dec     l
        jr      NZ, put_field
        ret
hexdigit:                               ; A = 0..15 -> '0'..'F'
        add     a, #'0
        cp      #'9 + 1
        ret     C
        add     a, #'A - '9 - 1
        ret
keyvalue:                               ; Taste -> 0..15, sonst Carry
        sub     #'0
        ret     C
        cp      #10
        ccf
        ret     NC
        sub     #'A - '0
        ret     C
        and     #0xDF                   ; Kleinbuchstaben zulassen
        add     a, #10
        cp      #16
        ccf
        ret
newline:
        ld      a, #13
        call    putc
        ld      a, #10
putc:
        call    0xF003
        .db     0x00                    ; CRT
        ret
ostr:                                   ; Text folgt hinter dem CALL
        ex      (sp), hl
        push    af
ostr_loop:
        ld      a, (hl)
        inc     hl
        or      a
        jr      Z, ostr_end
        call    putc
        jr      ostr_loop
ostr_end:
        pop     af
        ex      (sp), hl
        ret
