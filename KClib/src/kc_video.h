/* Gemeinsames der Bildmodule, nicht Teil der API.

   Bildspeicher (IRM, 8000h-BFFFh):
   KC85/2, /3: Zeilen sind verschachtelt, die Spalten 32..39 liegen in einem
   eigenen Block. Eine Farbe gilt fuer 8x4 Pixel.
   KC85/4: Adresse = 8000h + Spalte*256 + Zeile. Farben liegen an denselben
   Adressen in einer zweiten Ebene (Port 84h, Bit 1), je 8x1 Pixel. */
#ifndef KC_VIDEO_H
#define KC_VIDEO_H

#include "KClib.h"

__sfr __at(0x84) port84;
__sfr __at(0x88) port88;

#define CAOS_PORT84 (*(volatile unsigned char *)0x01F1)  /* Kopie von 84h */
#define IRM_BIT     0x04
#define COLOR_PLANE 0x02

/* Interrupts sind im Programm freigegeben, daher einfach sperren/freigeben.
   (__critical liest den Zustand mit LD A,I, das kann beim Z80 danebengehen.) */
#define LOCK()    __asm__("di")
#define UNLOCK()  __asm__("ei")

/* init.c */
extern unsigned char kc_model;
extern const unsigned char *kc_font;
extern unsigned char *kc_pixel_left[32], *kc_pixel_right[32];

/* irm.c */
void kc_irm_on(void);
void kc_irm_off(void);

/* blit.s, spread.s */
void kc_blit4(unsigned char *dst, const unsigned char *bits);
void kc_blit23(unsigned char *dst, const unsigned char *bits);
void kc_spread(unsigned char *p, unsigned int n);

/* plot_asm.s: ein Pixel, y nur 0..255 (unteres Byte) */
void kc_pset(unsigned int x, unsigned int y);

#endif
