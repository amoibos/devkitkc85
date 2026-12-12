/* Busschleife auf Core 1. Sie und alles, was sie liest, liegt im RAM, damit
 * sie nie auf den Flash warten muss; der Rest des Programms bleibt im Flash.
 * UNGETESTET: Zeitverhalten erst am Geraet bzw. mit Logikanalysator pruefen. */
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "hardware/timer.h"

#include "bus.h"
#include "module.h"
#include "pins.h"

#define BIT(pin)     (1u << (pin))
#define DATA_MASK    (0xFFull << PIN_D0)
#define STROBES      (BIT(PIN_MREQ) | BIT(PIN_IORQ))
#define DIRECTIONS   (BIT(PIN_RD) | BIT(PIN_WR))

static void input(uint pin)
{
    gpio_init(pin);
    gpio_disable_pulls(pin);        /* auch wegen Erratum RP2350-E9 */
}

void bus_init(void)
{
    uint pin;

    for (pin = PIN_A0; pin <= PIN_MEI; pin++)
        input(pin);
    for (pin = PIN_D0; pin < PIN_D0 + 8; pin++)
        input(pin);
    /* Bis die Schleife MEI weiterreicht, bleiben Module mit niedrigerer
     * Prioritaet freigegeben. */
    input(PIN_MEO);
    gpio_pull_up(PIN_MEO);
}

/* Ein laufender Z80 schaltet /MREQ staendig, auch im HALT (Refresh): in 200 us
 * ueber hundertmal. Ohne KC passiert dort nichts. */
bool bus_active(void)
{
    uint32_t start = time_us_32(), last = 0, now;
    unsigned edges = 0;

    while (time_us_32() - start < 200u) {
        now = gpio_get_all() & BIT(PIN_MREQ);
        edges += now != last;
        last = now;
    }
    return edges >= 20u;
}

void __not_in_flash_func(bus_run)(void)
{
    save_and_disable_interrupts();

    for (;;) {
        uint32_t pins = gpio_get_all();
        uint16_t address;
        uint8_t value = 0;
        bool hit, reading, slot;

        gpio_put(PIN_MEO, (pins >> PIN_MEI) & 1u);
        gpio_set_dir(PIN_MEO, GPIO_OUT);

        /* Zugriff = (/MREQ oder /IORQ) und (/RD oder /WR). Refresh und
         * Interruptquittung haben weder /RD noch /WR. */
        if ((pins & STROBES) == STROBES || (pins & DIRECTIONS) == DIRECTIONS)
            continue;

        pins = gpio_get_all();              /* alle Leitungen eingeschwungen */
        reading = !(pins & BIT(PIN_RD));
        slot = !(pins & BIT(PIN_MAD));
        address = (uint16_t)(pins >> PIN_A0);

        if (!(pins & BIT(PIN_MEI))) {
            hit = false;                    /* ein anderes Modul hat Vorrang */
        } else if (!(pins & BIT(PIN_MREQ))) {
            hit = reading && module_mem_read(address, &value);
        } else if (reading) {
            hit = module_io_read(address, slot, &value);
        } else {
            value = (uint8_t)(gpio_get_all64() >> PIN_D0);
            hit = module_io_write(address, slot, value);
        }

        if (hit) {
            gpio_put(PIN_MEO, 0);
            if (reading) {
                gpio_put_masked64(DATA_MASK, (uint64_t)value << PIN_D0);
                gpio_set_dir_out_masked64(DATA_MASK);
            }
        }

        /* Ende des Zugriffs abwarten */
        while ((gpio_get_all() & DIRECTIONS) != DIRECTIONS)
            ;
        if (hit && reading)
            gpio_set_dir_in_masked64(DATA_MASK);
    }
}
