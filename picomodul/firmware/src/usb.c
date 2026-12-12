/* USB-Massenspeicher: der PC sieht das Laufwerk im Flash. */
#include <string.h>

#include "tusb.h"

#include "disk.h"

/* ---- Deskriptoren ---- */

static const tusb_desc_device_t device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0xCAFE,             /* Testkennung aus den TinyUSB-Beispielen */
    .idProduct = 0x4B85,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

#define CONFIG_LENGTH (TUD_CONFIG_DESC_LEN + TUD_MSC_DESC_LEN)

static const uint8_t configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, CONFIG_LENGTH, 0, 100),
    TUD_MSC_DESCRIPTOR(0, 0, 0x01, 0x81, 64),
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return configuration;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static const char *const strings[] = { "devkitKC85", "KC85 Pico-Modul", "1" };
    static uint16_t out[32];
    uint8_t length = 0;

    (void)langid;
    if (index == 0) {
        out[1] = 0x0409;
        length = 1;
    } else if (index <= 3) {
        const char *s = strings[index - 1];
        while (s[length] && length < 31) {
            out[1 + length] = s[length];
            length++;
        }
    } else {
        return NULL;
    }
    out[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * length + 2));
    return out;
}

/* ---- Massenspeicher ---- */

static bool ejected;

void tud_mount_cb(void) { ejected = false; }

void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor[8], uint8_t product[16], uint8_t revision[4])
{
    (void)lun;
    memcpy(vendor, "devkit  ", 8);
    memcpy(product, "KC85 Pico-Modul ", 16);
    memcpy(revision, "1.0 ", 4);
}

bool tud_msc_test_unit_ready_cb(uint8_t lun)
{
    if (ejected)
        tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3A, 0x00);
    return !ejected;
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *count, uint16_t *size)
{
    (void)lun;
    *count = SECTOR_COUNT;
    *size = SECTOR_SIZE;
}

bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power, bool start, bool load_eject)
{
    (void)lun;
    (void)power;
    if (load_eject && !start) {
        disk_flush();
        ejected = true;
    }
    return true;
}

/* Mit CFG_TUD_MSC_EP_BUFSIZE = 512 kommen immer ganze Sektoren. */

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t size)
{
    (void)lun;
    if (offset != 0 || size != SECTOR_SIZE || !disk_get(lba, buffer))
        return -1;
    return (int32_t)size;
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t size)
{
    (void)lun;
    if (offset != 0 || size != SECTOR_SIZE || !disk_put(lba, buffer))
        return -1;
    return (int32_t)size;
}

int32_t tud_msc_scsi_cb(uint8_t lun, uint8_t const command[16], void *buffer, uint16_t size)
{
    (void)buffer;
    (void)size;
    if (command[0] == 0x35) {               /* SYNCHRONIZE CACHE */
        disk_flush();
        return 0;
    }
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00);
    return -1;
}
