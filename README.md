# devkitKC85

C library, tools and examples for writing programs for the KC85/2, /3 and /4
with [SDCC](https://sdcc.sourceforge.net/). One program runs on all three
models, `KC_init` detects the model itself.

## What KClib can do

- Text, 8×8 tiles and colours per cell, written directly to video memory
- Software sprites up to 32 pixels wide, positioned to the pixel
- Points, lines and circles
- Frame timing (about 50 frames per second) and screen pages on the KC85/4
- Two square wave channels, music and sound effects driven per frame
- Keyboard, and joystick on the M008 module
- Large ROMs up to 512 KB on the M049 module, including program code in banks

The interface is documented in [KClib/include/KClib.h](KClib/include/KClib.h),
design notes and measurements are in [docs/DESIGN.md](docs/DESIGN.md).

## Requirements

- SDCC (including `sdasz80` and `sdar`)
- GNU Make and Python 3
- Pillow, only for `tools/png2kc.py`
- [JKCEMU](http://www.jens-mueller.org/jkcemu/) to try things out; the emulator
  tests expect `emu/jkcemu-1.0.jar` and a JDK

The build rules have only been tried on Windows so far.

## Build and run

```
make -C examples/11_snake
```

The result is `examples/11_snake/build/SNAKE.KCC`. Load the file in JKCEMU and
enter `SNAKE` in the CAOS menu.

## Examples

| Folder | Shows |
|---|---|
| `01_hello` | the smallest program |
| `02_text` | text output |
| `03_tiles` | tiles from a PNG |
| `04_move` | keyboard and frame timing |
| `05_sound` | a scale and two notes at once |
| `06_sprite` | moving a sprite pixel by pixel |
| `07_pages` | page flipping on the KC85/4 |
| `08_bank` | reading a 480 KB ROM |
| `09_graphics` | lines and circles |
| `10_melody` | melody, accompaniment and effects |
| `11_snake` | Snake for one or two players |

### Snake

Choose `1` for one or `2` for two players in the intro. Player 1 steers with the
arrow keys, player 2 with WASD or the joystick. `BRK` aborts. The KC85 keyboard
only ever transmits one key, so both players can only steer truly at the same
time with the joystick.

## Your own program

A folder next to the examples needs a `Makefile`:

```make
NAME = MINE
SRCS = main.c
include ../../KClib/kclib.mk
```

and a `menu.s` with the word that shows up in the CAOS menu:

```
        .module menu
        .area   _CODE
        .db     0x7F, 0x7F
        .ascii  "MINE"
        .db     0x01
```

## ROM images for the M049

`tools/mkbanks.py` packs a program and data files into a ROM image, see
`examples/08_bank`. To start it on the KC with the module in slot 08:

```
SWITCH 4 0      (KC85/4 only)
SWITCH 8 41
BANK            (the menu word of the program)
```

## Tests

`tests/` contains test programs for the parts of the library.
`tests/bank/run.py` and `tests/rom/romtest.py` run automatically in JKCEMU.

## License

[MIT](LICENSE)
