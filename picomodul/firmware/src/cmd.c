#include <stdlib.h>
#include <string.h>

#include "cmd.h"
#include "ff.h"
#include "module.h"

enum { CMD_INFO = 1, CMD_DIR, CMD_OPEN, CMD_READ, CMD_MOUNT };

#define PER_PAGE   16
#define MAX_FILES  240      /* der Lader rechnet den Index in 8 Bit */
#define BLOCK      128

module_t module;
uint8_t rom_image[IMAGE_MAX];

typedef struct {
    char show[11];          /* Name 8, Typ 3, mit Leerzeichen */
    char path[13];          /* kurzer Name zum Oeffnen */
} entry_t;

static FATFS    fs;
static FIL      file;
static bool     file_open;
static entry_t  files[MAX_FILES];
static unsigned file_count;

static char kc_char(char c)
{
    if (c >= 'a' && c <= 'z')
        return (char)(c - 'a' + 'A');
    return (c >= 0x20 && c < 0x7F) ? c : '_';
}

static int by_name(const void *a, const void *b)
{
    return memcmp(((const entry_t *)a)->show, ((const entry_t *)b)->show, 11);
}

/* Alle *.KCC und *.ROM im Hauptverzeichnis, nach Namen sortiert. Das Laufwerk wird jedes
 * Mal neu eingebunden, weil der PC es inzwischen geaendert haben kann. */
static bool scan(void)
{
    DIR dir;
    FILINFO info;

    file_count = 0;
    file_open = false;
    if (f_mount(&fs, "", 1) != FR_OK || f_opendir(&dir, "/") != FR_OK)
        return false;
    while (file_count < MAX_FILES) {
        const char *dot;
        entry_t *e = &files[file_count];
        size_t i, length;
        char type[3];

        if (f_readdir(&dir, &info) != FR_OK)
            return false;
        if (!info.fname[0])
            break;
        if ((info.fattrib & (AM_DIR | AM_HID | AM_SYS)) || info.fname[0] == '.')
            continue;
        dot = strrchr(info.fname, '.');
        if (!dot || strlen(dot) != 4)
            continue;
        for (i = 0; i < 3; i++)
            type[i] = kc_char(dot[1 + i]);
        if (memcmp(type, "KCC", 3) && memcmp(type, "ROM", 3))
            continue;
        length = (size_t)(dot - info.fname);
        memset(e->show, ' ', 8);
        for (i = 0; i < length && i < 8; i++)
            e->show[i] = kc_char(info.fname[i]);
        memcpy(e->show + 8, type, 3);
        strcpy(e->path, info.altname[0] ? info.altname : info.fname);
        file_count++;
    }
    f_closedir(&dir);
    qsort(files, file_count, sizeof files[0], by_name);
    return true;
}

static bool is_image(unsigned index)
{
    return !memcmp(files[index].show + 8, "ROM", 3);
}

/* Die Funktionen fuellen module.reply und liefern die Laenge, -1 bei Fehler. */

static int cmd_dir(unsigned page)
{
    uint8_t *out = module.reply;
    unsigned first = page * PER_PAGE, count = 0, i;

    if (page == 0 && !scan())
        return -1;
    if (first < file_count)
        count = file_count - first < PER_PAGE ? file_count - first : PER_PAGE;
    *out++ = (uint8_t)file_count;
    *out++ = (uint8_t)count;
    for (i = 0; i < count; i++) {
        memcpy(out, files[first + i].show, 11);
        out[11] = is_image(first + i);  /* Attribut */
        out += 12;
    }
    return (int)(out - module.reply);
}

/* Naechster 128-Byte-Block der offenen Datei, Rest mit 0 aufgefuellt. */
static int cmd_read(void)
{
    UINT got;

    if (!file_open)
        return -1;
    memset(module.reply, 0, BLOCK);
    if (f_read(&file, module.reply, BLOCK, &got) != FR_OK || got == 0)
        return -1;
    return BLOCK;
}

static int cmd_open(unsigned index)
{
    file_open = false;
    if (index >= file_count || is_image(index)
        || f_open(&file, files[index].path, FA_READ) != FR_OK
        || f_size(&file) < BLOCK)
        return -1;
    file_open = true;
    return cmd_read();                  /* der KCC-Kopf */
}

/* Startadresse der Routine im Image (Format von tools/mkbanks.py): "KCROM",
 * Ladeadresse, Laenge, Start, Menuewort 7F 7F .. 01, Startroutine. */
static unsigned image_entry(uint32_t size)
{
    unsigned i;

    if (size < 64 || memcmp(rom_image, "KCROM", 5)
        || rom_image[11] != 0x7F || rom_image[12] != 0x7F)
        return 0;
    for (i = 13; i < 48; i++)
        if (rom_image[i] == 1)
            return BANK_SIZE + i + 1;   /* Fenster bei 4000h */
    return 0;
}

/* Antwort: 0 = kein ROM-Image, sonst 1, Steckplatz, Startadresse. */
static int cmd_mount(unsigned index)
{
    unsigned entry;
    UINT got;
    FSIZE_t size;

    if (index >= file_count)
        return -1;
    module.reply[0] = 0;
    if (!is_image(index))
        return 1;
    file_open = false;
    if (f_open(&file, files[index].path, FA_READ) != FR_OK)
        return -1;
    size = f_size(&file);
    if (size > IMAGE_MAX || f_read(&file, rom_image, (UINT)size, &got) != FR_OK
        || got != size || !(entry = image_entry(got)))
        return -1;
    module.image_size = got;
    module.mounted = 1;
    module.reply[0] = 1;
    module.reply[1] = module.slot;
    module.reply[2] = (uint8_t)entry;
    module.reply[3] = (uint8_t)(entry >> 8);
    return 4;
}

void cmd_poll(void)
{
    static uint8_t done;
    uint8_t request = module.request;
    int length;

    if (request == done)
        return;
    done = request;
    __sync_synchronize();

    module.length = module.position = 0;
    switch (module.command) {
    case CMD_INFO:
        memcpy(module.reply, "PK\1", 3);
        length = 3;
        break;
    case CMD_DIR:
        length = cmd_dir(module.param);
        break;
    case CMD_OPEN:
        length = cmd_open(module.param);
        break;
    case CMD_READ:
        length = cmd_read();
        break;
    case CMD_MOUNT:
        length = cmd_mount(module.param);
        break;
    default:
        length = -1;
    }

    if (module.request != request)      /* schon das naechste Kommando da */
        return;
    module.length = length > 0 ? (uint16_t)length : 0;
    __sync_synchronize();
    module.status = length < 0 ? STAT_ERROR : STAT_READY;
}
