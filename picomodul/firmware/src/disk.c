/* Flash als Blockgeraet fuer USB und FatFs. Der Flash wird in 4-KByte-Bloecken
 * geloescht, deshalb haelt ein Puffer den zuletzt beschriebenen Block.
 * Alles laeuft auf Core 0; Core 1 greift nie auf den Flash zu. */
#include <string.h>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/time.h"

#include "disk.h"
#include "ff.h"
#include "diskio.h"
#include "module.h"

#define NONE        UINT32_MAX
#define PER_BLOCK   (FLASH_SECTOR_SIZE / SECTOR_SIZE)

/* Geschrieben wird nur im USB-Betrieb, dann liegt kein ROM-Image im RAM:
 * der Puffer darf sich den Platz mit ihm teilen. */
#define cache rom_image
static uint32_t        cached = NONE;       /* Blocknummer im Laufwerk */
static bool            dirty;
static absolute_time_t last_write;

static const uint8_t *flash_at(uint32_t block)
{
    return (const uint8_t *)(XIP_BASE + DISK_OFFSET + block * FLASH_SECTOR_SIZE);
}

void disk_flush(void)
{
    uint32_t offset, interrupts;

    if (!dirty)
        return;
    offset = DISK_OFFSET + cached * FLASH_SECTOR_SIZE;
    if (memcmp(cache, flash_at(cached), FLASH_SECTOR_SIZE) != 0) {
        interrupts = save_and_disable_interrupts();
        flash_range_erase(offset, FLASH_SECTOR_SIZE);
        flash_range_program(offset, cache, FLASH_SECTOR_SIZE);
        restore_interrupts(interrupts);
    }
    dirty = false;
}

void disk_idle(void)
{
    if (dirty && absolute_time_diff_us(last_write, get_absolute_time()) > 200000)
        disk_flush();
}

bool disk_get(uint32_t sector, uint8_t *data)
{
    uint32_t block = sector / PER_BLOCK;
    uint32_t offset = (sector % PER_BLOCK) * SECTOR_SIZE;

    if (sector >= SECTOR_COUNT)
        return false;
    memcpy(data, (block == cached ? cache : flash_at(block)) + offset, SECTOR_SIZE);
    return true;
}

bool disk_put(uint32_t sector, const uint8_t *data)
{
    uint32_t block = sector / PER_BLOCK;

    if (sector >= SECTOR_COUNT)
        return false;
    if (block != cached) {
        disk_flush();
        memcpy(cache, flash_at(block), FLASH_SECTOR_SIZE);
        cached = block;
    }
    memcpy(cache + (sector % PER_BLOCK) * SECTOR_SIZE, data, SECTOR_SIZE);
    dirty = true;
    last_write = get_absolute_time();
    return true;
}

/* ---- FatFs ---- */

DSTATUS disk_initialize(BYTE drive) { return drive ? STA_NOINIT : 0; }
DSTATUS disk_status(BYTE drive)     { return drive ? STA_NOINIT : 0; }

DRESULT disk_read(BYTE drive, BYTE *buffer, LBA_t sector, UINT count)
{
    (void)drive;
    for (; count; count--, sector++, buffer += SECTOR_SIZE)
        if (!disk_get(sector, buffer))
            return RES_PARERR;
    return RES_OK;
}

DRESULT disk_write(BYTE drive, const BYTE *buffer, LBA_t sector, UINT count)
{
    (void)drive;
    for (; count; count--, sector++, buffer += SECTOR_SIZE)
        if (!disk_put(sector, buffer))
            return RES_PARERR;
    return RES_OK;
}

DRESULT disk_ioctl(BYTE drive, BYTE command, void *buffer)
{
    (void)drive;
    switch (command) {
    case CTRL_SYNC:        disk_flush();                          return RES_OK;
    case GET_SECTOR_COUNT: *(LBA_t *)buffer = SECTOR_COUNT;       return RES_OK;
    case GET_SECTOR_SIZE:  *(WORD *)buffer = SECTOR_SIZE;         return RES_OK;
    case GET_BLOCK_SIZE:   *(DWORD *)buffer = PER_BLOCK;          return RES_OK;
    default:                                                      return RES_PARERR;
    }
}
