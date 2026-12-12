# devkitKC85

C-Bibliothek, Werkzeuge und Beispiele, um mit [SDCC](https://sdcc.sourceforge.net/)
Programme für den KC85/2, /3 und /4 zu schreiben. Ein Programm läuft auf allen
drei Modellen, `KC_init` erkennt das Modell selbst.

## Was KClib kann

- Text, 8×8-Kacheln und Farben je Zelle, direkt in den Bildspeicher
- Software-Sprites bis 32 Pixel Breite, pixelgenau
- Punkte, Linien und Kreise
- Bildtakt (etwa 50 Bilder je Sekunde) und Bildseiten auf dem KC85/4
- Zwei Rechteckkanäle, Musik und Soundeffekte im Bildtakt
- Tastatur und Joystick am Modul M008
- Große ROMs bis 512 KByte auf dem Modul M049, auch mit Programmcode in Bänken

Die Schnittstelle steht mit Erläuterungen in
[KClib/include/KClib.h](KClib/include/KClib.h), Entwurf und Messwerte in
[docs/ENTWURF.md](docs/ENTWURF.md).

## Voraussetzungen

- SDCC (samt `sdasz80` und `sdar`)
- GNU Make und Python 3
- für `tools/png2kc.py` zusätzlich Pillow
- zum Ausprobieren [JKCEMU](http://www.jens-mueller.org/jkcemu/); die
  Emulatortests erwarten `emu/jkcemu-1.0.jar` und ein JDK

Die Bauregeln sind bisher nur unter Windows erprobt.

## Bauen und starten

```
make -C examples/11_snake
```

Das Ergebnis liegt in `examples/11_snake/build/SNAKE.KCC`. Die Datei in JKCEMU
laden und im CAOS-Menü `SNAKE` eingeben.

## Beispiele

| Ordner | Zeigt |
|---|---|
| `01_hello` | das kleinste Programm |
| `02_text` | Textausgabe |
| `03_tiles` | Kacheln aus einem PNG |
| `04_move` | Tastatur und Bildtakt |
| `05_sound` | Tonleiter und Zweiklang |
| `06_sprite` | ein Sprite pixelweise bewegen |
| `07_pages` | Seitenumschaltung auf dem KC85/4 |
| `08_bank` | ein ROM von 480 KByte lesen |
| `09_grafik` | Linien und Kreise |
| `10_melodie` | Melodie, Begleitung und Effekte |
| `11_snake` | Snake für ein oder zwei Spieler |

### Snake

Im Intro `1` für einen oder `2` für zwei Spieler wählen. Spieler 1 lenkt mit den
Pfeiltasten, Spieler 2 mit WASD oder dem Joystick. `BRK` bricht ab. Die
KC85-Tastatur überträgt immer nur eine Taste; wirklich gleichzeitig können
beide Spieler nur mit dem Joystick lenken.

## Eigenes Programm

Ein Ordner neben den Beispielen braucht ein `Makefile`:

```make
NAME = MEIN
SRCS = main.c
include ../../KClib/kclib.mk
```

und eine `menu.s` mit dem Wort, das im CAOS-Menü erscheint:

```
        .module menu
        .area   _CODE
        .db     0x7F, 0x7F
        .ascii  "MEIN"
        .db     0x01
```

## ROM-Images für das M049

`tools/mkbanks.py` packt ein Programm und Datendateien zu einem ROM-Image, siehe
`examples/08_bank`. Start am KC, mit dem Modul in Schacht 08:

```
SWITCH 4 0      (nur KC85/4)
SWITCH 8 41
BANK            (das Menüwort des Programms)
```

## Tests

`tests/` enthält Testprogramme zu den Teilen der Bibliothek. Automatisch laufen
`tests/bank/run.py` und `tests/rom/romtest.py` in JKCEMU.

## Lizenz

[MIT](LICENSE)
