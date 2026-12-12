/* Das Laufwerk im Flash: 512-Byte-Sektoren hinter der Firmware. */
#ifndef DISK_H
#define DISK_H

#include <stdbool.h>
#include <stdint.h>

#define DISK_OFFSET   (1024u * 1024u)       /* davor liegt die Firmware */
#define SECTOR_SIZE   512u
#define SECTOR_COUNT  ((PICO_FLASH_SIZE_BYTES - DISK_OFFSET) / SECTOR_SIZE)

bool disk_get(uint32_t sector, uint8_t *data);
bool disk_put(uint32_t sector, const uint8_t *data);
void disk_flush(void);
void disk_idle(void);       /* schreibt nach kurzer Ruhe zurueck */

#endif
