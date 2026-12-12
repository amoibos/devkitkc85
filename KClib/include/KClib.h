#ifndef KCLIB_H
#define KCLIB_H

/* ---- System ---- */
#define KC_MODEL_2  2
#define KC_MODEL_3  3
#define KC_MODEL_4  4

/* Call once before any screen function. */
void KC_init(void);
unsigned char KC_getModel(void);

/* ---- Screen: directly into video memory, x 0..39, y 0..31 ---- */
/* fg 0..15, bg 0..7 */
#define KC_COLOR(fg, bg)  ((unsigned char)(((fg) << 3) | (bg)))

void KC_clear(unsigned char color);
void KC_setColor(unsigned char x, unsigned char y, unsigned char color);
/* Characters 20h..5Fh; lower case letters are printed in upper case.
   The colour of the cells stays, the text is cut off at the end of the row. */
void KC_print(unsigned char x, unsigned char y, const char *text);

/* Scrolls the cell rows top..bottom up by one row, leaving an empty row at
   the bottom. Pixels only, the colours stay where they are. */
void KC_scrollUp(unsigned char top, unsigned char bottom);

/* ---- Screen pages, KC85/4 only (no effect on /2 and /3) ---- */
/* page 0 or 1. All drawing functions write to the draw page. Page 1 has
   undefined content after power-up: call KC_clear first. When the program ends
   the previous page is selected again. */
void KC_setDrawPage(unsigned char page);
void KC_showPage(unsigned char page);      /* best after KC_waitFrame */

/* ---- Tiles: 8x8 pixels, 8 bytes, most significant bit on the left ---- */
#define KC_TILE_BLOCKS  4

/* Registers count tiles as numbers first.. Only the pointer is remembered.
   Up to KC_TILE_BLOCKS blocks; the same first replaces the block. */
void KC_loadTiles(const unsigned char *tiles, unsigned char first,
                  unsigned char count);
/* Unknown numbers are not drawn. The colour stays. */
void KC_setTile(unsigned char x, unsigned char y, unsigned char tile);

/* ---- Software sprites: x in pixels 0..319, y 0..255 ---- */
#define KC_SPRITE_MAX_WIDTH  4          /* bytes, that is 32 pixels */

typedef struct {
    unsigned char width;                /* width in bytes (pixels / 8) */
    unsigned char height;               /* height in lines */
    const unsigned char *data;          /* line by line, most significant bit on the left */
} KC_sprite;

/* Combines the sprite with the screen by XOR: drawn twice at the same place,
   the background is back. The colours remain those of the cells. Clipped at the
   right and bottom edge. */
void KC_drawSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);
#define KC_eraseSprite(x, y, sprite)  KC_drawSprite((x), (y), (sprite))

/* ---- Points, lines, circles: x in pixels 0..319, y 0..255 ---- */
/* The colours remain those of the cells. Anything outside is dropped. */
#define KC_PLOT_SET    0                /* default */
#define KC_PLOT_CLEAR  1
#define KC_PLOT_XOR    2                /* drawing twice restores */

void KC_setPlotMode(unsigned char mode);
void KC_plot(unsigned int x, unsigned char y);
void KC_line(unsigned int x0, unsigned char y0,
             unsigned int x1, unsigned char y1);
/* Circle in pixels; the pixels of the KC85 are almost square. */
void KC_circle(unsigned int x, unsigned char y, unsigned char radius);

/* ---- Frame timing (about 50 per second) ---- */
void KC_waitFrame(void);

/* ---- Sound: two square wave channels, shared volume ---- */
#define KC_RIGHT  0                 /* CTC channel 0 */
#define KC_LEFT   1                 /* CTC channel 1 */

/* Divider for a frequency in Hz (14..20000). Frequency = 54688 / divider;
   the KC85/4 sounds a good 1 % higher because of its clock. */
#define KC_DIVIDER(hz)  ((unsigned int)((54688UL + (hz) / 2) / (hz)))

/* Divider 1..4096; 0 switches the channel off. The note keeps sounding until
   it is changed. Above 256 the divider is rounded to multiples of 16. */
void KC_tone(unsigned char channel, unsigned int divider);
void KC_setVolume(unsigned char volume);     /* 0 = mute .. 15 */
void KC_silence(void);                       /* both channels off */

/* ---- Music and sound effects driven per frame ---- */
typedef struct {
    unsigned int divider;               /* as for KC_tone, 0 = rest */
    unsigned char frames;               /* duration in frames, 1..255 */
} KC_note;

#define KC_NOTE(hz, frames)  { KC_DIVIDER(hz), (frames) }
#define KC_REST(frames)      { 0, (frames) }
#define KC_END               { 0, 0 }   /* end of the list */
#define KC_LOOP              { 1, 0 }   /* start over, music only */

/* One note list per channel; it has to stay valid as long as it plays.
   Equal notes in a row merge, put a short rest in between. */
void KC_playMusic(unsigned char channel, const KC_note *notes);
void KC_stopMusic(void);
/* The effect takes over the channel; the music continues silently and is
   heard again afterwards. A new effect replaces the old one. */
void KC_playEffect(unsigned char channel, const KC_note *notes);
/* Call once per frame, otherwise nothing happens. */
void KC_soundUpdate(void);

/* ---- Input: CAOS key codes, letters in upper case ---- */
#define KC_KEY_NONE   0x00
#define KC_KEY_BRK    0x03
#define KC_KEY_LEFT   0x08
#define KC_KEY_RIGHT  0x09
#define KC_KEY_DOWN   0x0A
#define KC_KEY_UP     0x0B
#define KC_KEY_ENTER  0x0D
#define KC_KEY_SPACE  0x20

/* The key held right now. There is only ever one. */
unsigned char KC_getKey(void);
/* Only on a change to a new key, otherwise 0. Poll once per frame. */
unsigned char KC_getKeyPressed(void);
void KC_waitKey(void);

/* ---- Joystick on the M008 module, independent of the keyboard ---- */
#define KC_JOY_UP     0x01
#define KC_JOY_DOWN   0x02
#define KC_JOY_LEFT   0x04
#define KC_JOY_RIGHT  0x08
#define KC_JOY_FIRE   0x30              /* both buttons */

/* Pressed directions and buttons as bits, always 0 without the module. */
unsigned char KC_getJoystick(void);

/* ---- Text output through CAOS at the cursor position ---- */
void KC_putchar(char c);
void KC_puts(const char *text);

/* ---- Large ROMs: segmented module M049, 32 banks of 16 KB ---- */
/* Window 4000h..7FFFh. Program, data and stack have to stay below it. */
#define KC_BANK_SIZE    0x4000u
#define KC_BANK_WINDOW  ((const unsigned char *)0x4000)

/* Call after KC_init. Looks for the module in slots 08 and 0C and maps in
   bank 0 (on the /4 instead of the RAM at 4000h). Returns the slot or 0. */
unsigned char KC_openBanks(void);
/* Call before the program ends: module off, RAM as before. */
void KC_closeBanks(void);
void KC_setBank(unsigned char bank);        /* 0..31, only after KC_openBanks */
/* Copies from the ROM, across bank boundaries too. The bank stays switched. */
void KC_bankCopy(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length);
/* Like KC_bankCopy, afterwards the previous bank is mapped in again. */
void KC_bankRead(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length);

/* ---- Program code in ROM banks ----
   A C file with  #pragma codeseg CODE_n  lives in ROM bank n (1..15). Whatever
   is called from outside gets the attribute __banked; in the Makefile CODEBANKS
   gives the highest number. KC_setBank/KC_bankCopy must not be called there,
   only KC_bankRead. KC_openBanks must have run before. */

#endif
