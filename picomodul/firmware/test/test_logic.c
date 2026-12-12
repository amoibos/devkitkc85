/* Test der Firmware-Logik auf dem PC: module.h und cmd.c mit echtem FatFs auf
 * einem Laufwerk im RAM. Angesprochen wird das Modul wie vom Lader ueber die
 * Ports. Bus, Flash und USB werden hier nicht geprueft. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cmd.h"
#include "ff.h"
#include "diskio.h"
#include "module.h"

#define SECTORS 4096

uint8_t lader_rom[ROM_SIZE] = { 0x7F, 0x7F, 'P', 'I', 'C', 'O', 1, [ROM_SIZE - 1] = 0x5A };

static uint8_t ram_disk[SECTORS][512];

DSTATUS disk_initialize(BYTE d) { (void)d; return 0; }
DSTATUS disk_status(BYTE d) { (void)d; return 0; }
DRESULT disk_read(BYTE d, BYTE *b, LBA_t s, UINT n) { (void)d; memcpy(b, ram_disk[s], n * 512); return RES_OK; }
DRESULT disk_write(BYTE d, const BYTE *b, LBA_t s, UINT n) { (void)d; memcpy(ram_disk[s], b, n * 512); return RES_OK; }
DRESULT disk_ioctl(BYTE d, BYTE c, void *b)
{
    (void)d;
    if (c == GET_SECTOR_COUNT) *(LBA_t *)b = SECTORS;
    if (c == GET_BLOCK_SIZE) *(DWORD *)b = 8;
    return RES_OK;
}

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint8_t in(uint8_t port)
{
    uint8_t v = 0xFF;
    module_io_read(port, false, &v);
    return v;
}

/* wie pk_cmd in port.s; true = ohne Fehler */
static bool command(uint8_t cmd, uint8_t param)
{
    module_io_write(PORT_DATA, false, param);
    module_io_write(PORT_CMD, false, cmd);
    CHECK(in(PORT_CMD) == STAT_BUSY);
    cmd_poll();
    return !(in(PORT_CMD) & STAT_ERROR);
}

static void receive(uint8_t *out, int n)
{
    while (n--) {
        CHECK(in(PORT_CMD) & STAT_READY);
        *out++ = in(PORT_DATA);
    }
}

static void put_file(const char *name, const uint8_t *data, UINT size)
{
    FIL f;
    UINT n;
    CHECK(f_open(&f, name, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    CHECK(f_write(&f, data, size, &n) == FR_OK && n == size);
    f_close(&f);
}

int main(void)
{
    static FATFS fs;
    static uint8_t work[4096], data[500], got[512];
    const MKFS_PARM options = { FM_FAT | FM_SFD, 1, 0, 0, 0 };
    uint8_t v, name[16];
    int i;

    /* ROM und Port 80h */
    CHECK(!module_mem_read(0xC000, &v));                    /* noch aus */
    CHECK(!module_io_write(PORT_CMD, false, 1));
    CHECK(!module_io_write(PORT_CTRL, false, 0xC1));        /* fremder Schacht */
    CHECK(module_io_read(PORT_CTRL, true, &v) && v == 0xF7);
    CHECK(module_io_write(PORT_CTRL, true, 0xC1));
    CHECK(module_mem_read(0xC000, &v) && v == 0x7F);
    CHECK(module_mem_read(0xDFFF, &v) && v == 0x5A);
    CHECK(!module_mem_read(0xBFFF, &v));
    CHECK(!module_mem_read(0xE000, &v));

    CHECK(f_mkfs("", &options, work, sizeof work) == FR_OK);
    CHECK(f_mount(&fs, "", 1) == FR_OK);
    for (i = 0; i < (int)sizeof data; i++)
        data[i] = (uint8_t)(i * 7);
    for (i = 0; i < 18; i++) {                              /* zwei Seiten */
        char file[32];
        sprintf(file, "P%02d.KCC", 17 - i);
        put_file(file, data, sizeof data);
    }
    put_file("ein langer name.kcc", data, 200);
    put_file("LIESMICH.TXT", data, 10);
    put_file("KURZ.KCC", data, 20);                         /* ohne Kopf */

    CHECK(command(1, 0));
    receive(got, 3);
    CHECK(!memcmp(got, "PK\1", 3));
    CHECK(in(PORT_CMD) == 0);

    CHECK(command(2, 0));
    receive(got, 2);
    CHECK(got[0] == 20 && got[1] == 16);
    receive(got, 16 * 12);
    CHECK(!memcmp(got, "EIN LANGKCC", 11));
    CHECK(!memcmp(got + 12, "KURZ    KCC", 11));
    CHECK(!memcmp(got + 24, "P00     KCC", 11));

    CHECK(command(2, 1));
    receive(got, 2);
    CHECK(got[0] == 20 && got[1] == 4);
    receive(got, 4 * 12);
    memcpy(name, got + 36, 11);
    CHECK(!memcmp(name, "P17     KCC", 11));

    CHECK(command(3, 0));                                   /* langer Name */
    receive(got, 128);
    CHECK(!memcmp(got, data, 128));
    CHECK(command(4, 0));
    receive(got, 128);
    CHECK(!memcmp(got, data + 128, 72) && got[72] == 0 && got[127] == 0);
    CHECK(!command(4, 0));                                  /* Dateiende */

    CHECK(command(3, 19));                                  /* P17 komplett */
    receive(got, 128);
    for (i = 128; i < 384; i += 128) {
        CHECK(command(4, 0));
        receive(got + i, 128);
    }
    CHECK(!memcmp(got, data, 384));

    CHECK(!command(3, 1));                                  /* zu kurz */
    CHECK(!command(3, 20));                                 /* gibt es nicht */
    CHECK(!command(9, 0));

    /* ROM-Image: Kopf wie von mkbanks.py, drei Segmente */
    {
        static uint8_t image[3 * BANK_SIZE];
        static const uint8_t head[] = { 'K', 'C', 'R', 'O', 'M', 0, 2, 0, 1, 7, 2,
                                        0x7F, 0x7F, 'B', 'A', 'N', 'K', 1 };
        for (i = 0; i < (int)sizeof image; i++)
            image[i] = (uint8_t)(i / BANK_SIZE * 50 + i);
        memcpy(image, head, sizeof head);
        CHECK(f_mount(&fs, "", 1) == FR_OK);
        put_file("BANK.ROM", image, sizeof image);
        put_file("KAPUTT.ROM", data, sizeof data);
        {
            FIL f;
            CHECK(f_open(&f, "RIESIG.ROM", FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
            CHECK(f_lseek(&f, IMAGE_MAX + 1) == FR_OK);
            f_close(&f);
        }

        CHECK(module_io_write(0x0800 | PORT_CTRL, true, 0xC1));
        CHECK(command(2, 0));
        receive(got, 2);
        CHECK(got[0] == 23);
        receive(got, 16 * 12);
        CHECK(!memcmp(got, "BANK    ROM\1", 12));
        CHECK(!memcmp(got + 12, "EIN LANGKCC\0", 12));
        CHECK(!memcmp(got + 24, "KAPUTT  ROM", 11));
        CHECK(command(2, 1));
        receive(got, 2 + 7 * 12);
        CHECK(!memcmp(got + 2 + 6 * 12, "RIESIG  ROM", 11));

        CHECK(command(5, 1));                               /* KCC */
        receive(got, 1);
        CHECK(got[0] == 0);
        CHECK(!command(3, 0));                              /* ROM nicht als KCC */
        CHECK(!command(5, 2));                              /* kein KCROM */
        CHECK(!command(5, 22));                             /* zu gross */

        CHECK(command(5, 0));
        receive(got, 4);
        CHECK(got[0] == 1 && got[1] == 0x08 && got[2] == 0x12 && got[3] == 0x40);
        CHECK(module_mem_read(0xC000, &v) && v == 0x7F);    /* noch der Lader */

        CHECK(module_io_write(0x0800 | PORT_CTRL, true, 0x41));
        CHECK(module_io_read(PORT_CTRL, true, &v) && v == 0x74);
        CHECK(module_mem_read(0x4000, &v) && v == 'K');
        CHECK(module_mem_read(0x7FFF, &v) && v == image[0x3FFF]);
        CHECK(!module_mem_read(0xC000, &v));
        CHECK(!module_mem_read(0x8000, &v));
        CHECK(!module_io_read(PORT_CMD, false, &v));        /* Ports weg */
        module_io_write(PORT_CTRL, true, 0x41 | 2 << 1);
        CHECK(module_mem_read(0x4005, &v) && v == image[2 * BANK_SIZE + 5]);
        module_io_write(PORT_CTRL, true, 0x41 | 3 << 1);    /* hinter dem Ende */
        CHECK(module_mem_read(0x4000, &v) && v == 0xFF);
        module_io_write(PORT_CTRL, true, 0xC1 | 1 << 1);
        CHECK(module_mem_read(0xC000, &v) && v == image[BANK_SIZE]);
    }

    module_reset();                                         /* KC aus */
    CHECK(!module_mem_read(0xC000, &v));
    CHECK(module_io_read(PORT_CTRL, true, &v) && v == 0xF7);

    printf(failures ? "%d Fehler\n" : "alle Pruefungen bestanden\n", failures);
    return failures != 0;
}
