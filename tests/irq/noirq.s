;; cross-check: without the wrapper
        .module noirq
        .globl  kc_irq_install, kc_irq_remove
        .area   _CODE
kc_irq_install:
kc_irq_remove:
        ret
