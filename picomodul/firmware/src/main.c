/* Zwei Betriebsarten, danach gewaehlt, ob am Schacht ein Z80 arbeitet:
 *
 *   im KC     Core 1 bedient den Z80-Bus, Core 0 die Kommandos des Laders.
 *             Der Flash wird nur gelesen, USB bleibt aus.
 *   ohne KC   USB-Laufwerk. Der Bus wird nicht bedient.
 *
 * Aendert sich das, startet der Pico neu. */
#include "hardware/watchdog.h"
#include "pico/multicore.h"
#include "pico/time.h"
#include "tusb.h"

#include "bus.h"
#include "cmd.h"
#include "disk.h"
#include "ff.h"
#include "module.h"

/* Beim ersten Start ist der Flash leer: Laufwerk anlegen. */
static void format_if_empty(void)
{
    static FATFS fs;
    /* wie in disk.c: im USB-Betrieb ist rom_image frei; vorn liegt der Puffer */
    uint8_t *work = rom_image + 4096;
    const MKFS_PARM options = { FM_FAT | FM_SFD, 1, 0, 0, 0 };

    if (f_mount(&fs, "", 1) == FR_NO_FILESYSTEM
        && f_mkfs("", &options, work, FF_MAX_SS * 8) == FR_OK
        && f_mount(&fs, "", 1) == FR_OK) {
        f_setlabel("KCPICO");
        disk_flush();
    }
    f_unmount("");
}

/* true, wenn der Bus seit ms Millisekunden nicht mehr zur Betriebsart passt */
static bool mode_changed(bool in_kc, uint32_t ms)
{
    static absolute_time_t since;
    static bool differs;

    if (bus_active() == in_kc) {
        differs = false;
    } else if (!differs) {
        differs = true;
        since = get_absolute_time();
    }
    return differs && absolute_time_diff_us(since, get_absolute_time()) > 1000ll * ms;
}

int main(void)
{
    bus_init();
    sleep_ms(1);

    /* Haelt der KC den Z80 beim Einschalten noch im Reset, beginnt der Pico als
     * Laufwerk und startet neu, sobald der Bus lebt. */
    if (bus_active()) {
        /* Zuerst der Bus: der KC soll das ROM so frueh wie moeglich sehen. */
        multicore_launch_core1(bus_run);
        /* 2 s Geduld, damit ein Druck auf RESET nichts ausloest */
        while (!mode_changed(true, 2000))
            cmd_poll();
    } else {
        format_if_empty();
        tusb_init();
        while (!mode_changed(false, 100)) {
            tud_task();
            disk_idle();
        }
        disk_flush();
    }
    watchdog_reboot(0, 0, 0);
    for (;;)
        ;
}
