/* Shared by the screen modules, not part of the API.

   Video memory (IRM, 8000h-BFFFh):
   KC85/2, /3: the lines are interleaved, columns 32..39 are in a block of their
   own. One colour applies to 8x4 pixels.
   KC85/4: address = 8000h + column*256 + line. The colours are at the same
   addresses in a second plane (port 84h, bit 1), 8x1 pixels each. */
#ifndef KC_VIDEO_H
#define KC_VIDEO_H

#include "KClib.h"

__sfr __at(0x84) port84;
__sfr __at(0x88) port88;

#define CAOS_PORT84 (*(volatile unsigned char *)0x01F1)  /* copy of 84h */
#define IRM_BIT     0x04
#define COLOR_PLANE 0x02

/* Interrupts are enabled in the program, so simply disable/enable them.
   (__critical reads the state with LD A,I, which can go wrong on the Z80.) */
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

/* plot_asm.s: one pixel, y only 0..255 (low byte) */
void kc_pset(unsigned int x, unsigned int y);

#endif
