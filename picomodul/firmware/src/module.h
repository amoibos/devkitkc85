/* Das Modul aus Sicht des Z80-Busses, ohne Hardware. Nach dem Einschalten ist
 * es das Lader-ROM mit den Ports 40h/41h, nach MOUNT ein segmentiertes ROM wie
 * das M049. Core 1 ruft die module_*-Funktionen auf, Core 0 beantwortet
 * die Kommandos (cmd.c). Auch auf dem PC uebersetzbar (test/). */
#ifndef MODULE_H
#define MODULE_H

#include <stdbool.h>
#include <stdint.h>

#define MODULE_TYPE   0xF7u     /* Strukturbyte wie M025, 8K USER PROM */
#define ROM_SIZE      0x2000u

#define MAPPER_TYPE   0x74u     /* M049: 32 Segmente zu 16 KByte */
#define BANK_SIZE     0x4000u
#define IMAGE_MAX     0x78000u  /* 30 Segmente = 480 KByte im SRAM */

#define PORT_CTRL     0x80u
#define PORT_CMD      0x40u
#define PORT_DATA     0x41u

#define STAT_BUSY     0x01u
#define STAT_READY    0x02u
#define STAT_ERROR    0x80u

#define REPLY_MAX     200u      /* DIR: 2 + 16 * 12 */

/* immer einbetten: ein Aufruf koennte im Flash landen */
#define MODULE_INLINE static inline __attribute__((always_inline))

typedef struct {
    volatile uint8_t  control;          /* Steuerbyte von Port 80h */
    volatile uint8_t  slot;             /* Steckplatz, aus B beim OUT */
    volatile uint8_t  mounted;          /* MOUNT fertig, Wechsel steht aus */
    volatile uint8_t  mapper;           /* 1: wir sind das M049 */
    uint32_t          image_size;
    volatile uint8_t  status;
    volatile uint8_t  param, command;
    volatile uint8_t  request;          /* zaehlt die Kommandos */
    volatile uint16_t length, position;
    uint8_t           reply[REPLY_MAX];
} module_t;

extern module_t module;
extern uint8_t lader_rom[ROM_SIZE];     /* nicht const: soll im RAM liegen */
extern uint8_t rom_image[IMAGE_MAX];

MODULE_INLINE void module_reset(void)
{
    module.control = 0;
    module.mounted = module.mapper = 0;
    module.status = 0;
    module.param = 0;
    module.length = module.position = 0;
}

/* Die vier Zugriffe liefern true, wenn das Modul angesprochen ist. */

MODULE_INLINE bool module_mem_read(uint16_t address, uint8_t *value)
{
    uint8_t control = module.control;

    if (!(control & 1u))
        return false;
    if (module.mapper) {                /* Basis Bit 6-7, Segment Bit 1-5 */
        uint32_t offset;

        if ((address >> 14) != (control >> 6))
            return false;
        offset = ((control >> 1) & 0x1Fu) * BANK_SIZE + (address & (BANK_SIZE - 1u));
        *value = offset < module.image_size ? rom_image[offset] : 0xFF;
        return true;
    }
    if ((address >> 13) != (control >> 5))
        return false;
    *value = lader_rom[address & (ROM_SIZE - 1u)];
    return true;
}

/* slot: /MAD ist aktiv, der Steckplatz ist also unserer */
MODULE_INLINE bool module_io_read(uint16_t address, bool slot, uint8_t *value)
{
    uint8_t port = (uint8_t)address;

    if (port == PORT_CTRL && slot) {
        *value = module.mapper ? MAPPER_TYPE : MODULE_TYPE;
        return true;
    }
    if (!(module.control & 1u) || module.mapper)
        return false;
    if (port == PORT_CMD) {
        *value = module.status;
        return true;
    }
    if (port != PORT_DATA)
        return false;
    *value = 0;
    if ((module.status & STAT_READY) && module.position < module.length) {
        *value = module.reply[module.position];
        if (++module.position == module.length)
            module.status = 0;
    }
    return true;
}

MODULE_INLINE bool module_io_write(uint16_t address, bool slot, uint8_t value)
{
    uint8_t port = (uint8_t)address;

    if (port == PORT_CTRL && slot) {
        /* Erst jetzt wechseln: bis hierhin liest der Z80 noch den Lader. */
        if (module.mounted) {
            module.mounted = 0;
            module.mapper = 1;
        }
        module.slot = (uint8_t)(address >> 8);
        module.control = value;
        return true;
    }
    if (!(module.control & 1u) || module.mapper)
        return false;
    if (port == PORT_DATA) {
        module.param = value;
        return true;
    }
    if (port != PORT_CMD)
        return false;
    /* BUSY sofort setzen: der Z80 fragt gleich danach den Status ab. */
    module.status = STAT_BUSY;
    module.command = value;
    __sync_synchronize();
    module.request++;
    return true;
}

#endif
