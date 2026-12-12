;; CAOS menu word. Linked even before crt0.
        .module menu
        .area   _CODE
        .db     0x7F, 0x7F
        .ascii  "HELLO"
        .db     0x01
        ;; The program code (crt0) follows directly.
