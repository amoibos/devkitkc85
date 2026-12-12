;; CAOS-Menuewort. Wird noch vor crt0 gelinkt.
        .module menu
        .area   _CODE
        .db     0x7F, 0x7F
        .ascii  "HELLO"
        .db     0x01
        ;; Der Programmcode (crt0) folgt direkt.
