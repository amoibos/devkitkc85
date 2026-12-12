# devkitKC85: design

C library modelled on devkitSMS for the **KC85/2, KC85/3 and KC85/4**.
KC85/1, KC87, Z1013, A5105 and KC compact are not supported.

Status: draft. Hardware statements marked with (*) were written from memory and
have to be checked against the system manual and the emulator before they are
implemented.

## Goals

- Write games in C without knowing how the video memory is organised.
- One source and **one** program file for all three models.
- Runs with the basic 16 KB of RAM of the /2 and /3 (*).

## Tools

| Purpose | Tool |
|---|---|
| Compiler, assembler, linker | SDCC 4.6 (`-mz80`) |
| Program file | `tools/ihx2kcc.py` (Intel hex to KCC) |
| Graphics conversion | `tools/png2kc.py` |
| Testing | JKCEMU, finally real hardware |

## Project layout

```
devkitKC85/
  KClib/
    include/KClib.h      public API
    src/crt0_kc.s        menu word, stack, return to CAOS
    src/init.c           model detection
    src/*.c, src/*.s     one module per group of functions
    kclib.mk             common build rules
  tools/
  examples/
  tests/
  docs/
```

## API

```c
/* System */
#define KC_MODEL_2  2
#define KC_MODEL_3  3
#define KC_MODEL_4  4
void          KC_init(void);
unsigned char KC_getModel(void);
void          KC_waitFrame(void);

/* Screen: x in cells 0..39, y in cells 0..31 */
#define KC_COLOR(fg, bg)  (((fg) << 3) | (bg))        /* (*) */
void KC_clear(unsigned char color);
void KC_loadTiles(const unsigned char *tiles, unsigned char first, unsigned char count);
void KC_setTile(unsigned char x, unsigned char y, unsigned char tile);
void KC_setColor(unsigned char x, unsigned char y, unsigned char color);
void KC_print(unsigned char x, unsigned char y, const char *text);

/* Software sprites: x in pixels 0..319, y 0..255 */
void KC_drawSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);
void KC_eraseSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);

/* Input */
unsigned char KC_getKey(void);          /* 0 = no key */
unsigned char KC_getKeyPressed(void);   /* newly pressed only */

/* Sound */
void KC_tone(unsigned char channel, unsigned int divider);  /* 0 = off */
void KC_setVolume(unsigned char volume);                    /* shared */
void KC_silence(void);

/* KC85/4 only, no effect otherwise */
void KC_setDrawPage(unsigned char page);
void KC_showPage(unsigned char page);
```

## Decisions

**One program file.** `KC_init` detects the model and selects the drawing
routines. This costs space for both variants. If memory gets tight, a build
switch for a single variant will be added.

**Colour per 8×8 cell.** `KC_setColor` colours a whole cell on every model. The
finer colour resolution of the /4 (8×1) is left to a later extension.

**Tiles live in RAM or in the program.** `KC_loadTiles` only remembers pointers,
nothing is copied.

**Joystick through the M008 only.** `KC_getJoystick` reads its PIO (port 90h).
The keyboard only ever transmits one key, so truly simultaneous input of two
players needs the joystick.

## Hardware points to settle first

1. Layout of the video memory (IRM) on the /2 and /3 and on the /4, switching
   the IRM in and out (*).
2. Reliable model detection (*).
3. Frame timing on the CTC for `KC_waitFrame` without disturbing the CAOS
   interrupts (*).
4. Free RAM area, load address and stack under CAOS (*).
5. ~~KCC header and menu word for starting the program.~~ Settled: `01_hello`
   runs in JKCEMU 1.0 (`emu/jkcemu-1.0.jar`) on KC85/2, /3 and /4.

## IX and interrupts

SDCC uses IX as frame pointer, but the CAOS interrupt routines access their
variables through IX+d (IX = 01F0h). At program start `KClib/src/irq.s`
therefore redirects every used vector 01E2h–01EEh to a wrapper that sets IX, and
restores the vectors when the program ends.

Test: `tests/irq` (passed in JKCEMU on /2, /3, /4; the cross-check `NOIRQ.KCC`
without the wrapper shows memory errors on the /3).

Rules for the library:

- Direct CAOS calls set IX themselves (see `caos.s`).
- If a program or a later CAOS call installs its own interrupt vectors, their
  routine has to preserve IX itself.

## Screen output (status)

`KC_init`, `KC_clear`, `KC_setColor`, `KC_print` and `KC_waitKey` are done
(`examples/02_text`). The picture was checked pixel by pixel in JKCEMU on /2, /3
and /4. This settles hardware points 1 and 2.

- IRM: port 88h, bit 2. CAOS calls programs with the IRM switched in, the
  previous state has to be kept.
- /4: colour plane through port 84h, bit 1; CAOS keeps the copy of the port at
  01F1h.
- Model: the /4 is detected from the hardware. /2 and /3 are only told apart by
  the location of the CAOS character set.
- Character set: the one of CAOS (pointer at B7A6h), 20h–5Fh only. It looks
  slightly different depending on the model.

## Tiles (status)

`KC_loadTiles` (up to 4 blocks) and `KC_setTile` are done, `tools/png2kc.py`
creates tile data from PNG files (`examples/03_tiles`). Checked pixel by pixel in
JKCEMU on /2, /3, /4.

Speed: the write routines and `KC_setTile` are written in assembler
(`KClib/src/blit.s`). Time in JKCEMU from program start until it waits for a
key:

| Example | Model | C only | writing in ASM | `KC_setTile` in ASM |
|---|---|---|---|---|
| `03_tiles` | /2, /3 | 3.7 s | 1.4 s | 1.0 s |
| `03_tiles` | /4 | 3.4 s | 1.6 s | 1.1 s |
| `02_text` | /2, /3 | 1.0 s | 0.5 s | 0.5 s |
| `02_text` | /4 | 1.4 s | 0.8 s | 0.8 s |

`KC_print` is written in assembler as well (`KClib/src/text.s`, `tests/text`).
Measured with a full screen: 678 instead of 945 cycles per character on /2 and
/3, 470 instead of 745 on the /4.

The screen functions expect interrupts to be enabled: they disable them with DI
and enable them again with EI.

## Input and frame timing (status)

`KC_waitFrame`, `KC_getKey`, `KC_getKeyPressed` are done (`examples/04_move`,
`tests/input`), checked in JKCEMU on /2, /3, /4. This settles hardware point 3:
CTC channel 2 (port 8Eh) counts the frames anyway, the library only reads the
counter and reprograms nothing. 250 frames take about 5 s.

Key code: 01FDh (0 after release). When the program ends, `crt0` waits for the
release and discards the key so that it does not end up in the CAOS input.

## Sound (status)

`KC_tone`, `KC_setVolume`, `KC_silence` are done (`examples/05_sound`,
`tests/sound`). CTC channel 0 (right) and 1 (left), frequency = clock /
(32 × divider). The volume is stored inverted in port 89h, bits 4–1, and applies
to both channels. CTC channel 2 is left alone (`KC_waitFrame`). `crt0` switches
the sound off when the program ends and restores the volume.

Checked in JKCEMU are the periods of the CTC outputs and the port bits, not how
it sounds.

## Music and effects (status)

`KC_playMusic`, `KC_playEffect`, `KC_stopMusic` and `KC_soundUpdate` are done
(`KClib/src/music.c`, `examples/10_melody`, `tests/music`; note sequence checked
in JKCEMU on /2, /3, /4). The player does not run in an interrupt: the program
calls `KC_soundUpdate` once per frame. If one pass takes longer than a frame,
the music slows down accordingly.

## Sprites (status)

`KC_drawSprite` / `KC_eraseSprite` are done (`examples/06_sprite`,
`tests/sprite`): XOR, up to 32 pixels wide, positioned to the pixel, clipped at
the right and bottom edge. Checked pixel by pixel in JKCEMU on /2, /3, /4.
`png2kc.py --sprite` creates the data.

Drawing a 16×16 sprite once (measured in CPU cycles; a frame has about 35,000):

| Shift (x & 7) | /3 | /4 |
|---|---|---|
| 0 | 13,100 | 8,300 |
| 4 | 21,900 | 16,600 |
| 7 | 27,700 | 22,500 |

Moving means drawing twice and therefore often takes longer than a frame. Most
of the time goes into shifting at run time; pre-shifted data would save it (at
the cost of memory).

## Screen pages of the /4 (status)

`KC_setDrawPage` and `KC_showPage` are done (`examples/07_pages`, `tests/pages`).
Port 84h: bit 0 selects the displayed page, bit 2 the page for CPU accesses; the
CAOS copy at 01F1h is updated too. The area from A800h with the CAOS variables
always stays in page 0. `crt0` restores the previous page when the program ends.
No effect on /2 and /3.

With double buffering the program has to remember the sprite positions per page,
see `07_pages`.

## Points, lines, circles (status)

`KC_plot`, `KC_line`, `KC_circle` and `KC_setPlotMode` (set, clear, XOR) write
directly to the video memory without a copy in RAM (`examples/09_graphics`,
`tests/plot`; pixel exact in JKCEMU on /2, /3, /4). Bresenham. Lines that lie
completely on the screen advance address and bit mask in assembler; the loop is
patched in RAM before every line (self-modifying code, so it does not run from a
ROM). Lines that leave the screen on the right go through `kc_pset` and are
slower. Measured on flat lines: about 190 cycles per pixel on /2 and /3, about
130 on the /4, that is about 9,000 and 13,000 pixels per second (before: about
750 and 580 cycles).

## Modules and size

Every file in `KClib/src` is a module in `kclib.lib`; only what the program uses
gets linked (`HELLO` about 350 bytes, `07_pages` about 2.8 KB). New functions
that not everyone needs therefore belong in a file of their own.

## Code in ROM banks (status)

A C file with `#pragma codeseg CODE_n` lives in bank n (1..15) of the M049,
calls from outside go through `__banked`; set `CODEBANKS = n` in the Makefile.
`KClib/src/bankcall.s` provides `get_bank`/`set_bank` for the SDCC trampoline,
`mkbanks.py --code n` places the banks before the data. In a code bank use only
`KC_bankRead` (it restores the bank). Test: `tests/bankcode` (passed in JKCEMU
on /2, /3, /4). `tests/rom` starts a ROM image in JKCEMU and checks memory
cells.

`KC_scrollUp(top, bottom)` scrolls text rows up (pixels only).

## Order of implementation

1. `crt0`, `ihx2kcc.py` and an empty program that starts in JKCEMU and returns
   to CAOS.
2. `KC_clear` and `KC_print` for /2 and /3, then /4.
3. Tiles and colours.
4. Keyboard and `KC_waitFrame`.
5. Sprites, sound, page switching.
