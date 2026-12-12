# devkitKC85: Entwurf

C-Bibliothek nach dem Vorbild von devkitSMS für **KC85/2, KC85/3 und KC85/4**.
KC85/1, KC87, Z1013, A5105 und KC compact werden nicht unterstützt.

Stand: Entwurf. Hardwareangaben mit (*) stammen aus dem Gedächtnis und sind vor
der Implementierung gegen Systemhandbuch und Emulator zu prüfen.

## Ziele

- Spiele in C schreiben, ohne die Bildspeicher-Organisation zu kennen.
- Ein Quelltext und **eine** Programmdatei für alle drei Modelle.
- Lauffähig mit dem Grundausbau von 16 KByte RAM beim /2 und /3 (*).

## Werkzeuge

| Zweck | Werkzeug |
|---|---|
| Compiler, Assembler, Linker | SDCC 4.6 (`-mz80`), lokal vorhanden |
| Programmdatei | `tools/ihx2kcc.py` (Intel-Hex nach KCC) |
| Grafikkonvertierung | `tools/png2kc.py` |
| Test | JKCEMU, am Ende echte Hardware |

## Projektstruktur

```
devkitKC85/
  KClib/
    include/KClib.h      öffentliche API
    src/crt0_kc.s        Menüwort, Stack, Rückkehr zu CAOS
    src/system.c         Modellerkennung, Takt
    src/*.c, src/*.s     je Funktionsgruppe ein Modul
    kclib.mk             gemeinsame Bauregeln
  tools/
  examples/
    01_hello/
    02_text/
    03_tiles/
    04_move/
    05_sound/
    06_sprite/
    07_pages/
    09_grafik/
    10_melodie/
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

/* Bild: x in Zellen 0..39, y in Zellen 0..31 */
#define KC_COLOR(fg, bg)  (((fg) << 3) | (bg))        /* (*) */
void KC_clear(unsigned char color);
void KC_loadTiles(const unsigned char *tiles, unsigned char first, unsigned char count);
void KC_setTile(unsigned char x, unsigned char y, unsigned char tile);
void KC_setColor(unsigned char x, unsigned char y, unsigned char color);
void KC_print(unsigned char x, unsigned char y, const char *text);

/* Software-Sprites: x in Pixeln 0..319, y 0..255 */
void KC_drawSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);
void KC_eraseSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);

/* Eingabe */
unsigned char KC_getKey(void);          /* 0 = keine Taste */
unsigned char KC_getKeyPressed(void);   /* nur neu gedrückt */

/* Ton */
void KC_tone(unsigned char channel, unsigned int divider);  /* 0 = aus */
void KC_setVolume(unsigned char volume);                    /* gemeinsam */
void KC_silence(void);

/* Nur KC85/4, sonst wirkungslos */
void KC_setDrawPage(unsigned char page);
void KC_showPage(unsigned char page);
```

## Entscheidungen

**Eine Programmdatei.** `KC_init` erkennt das Modell und wählt die
Zeichenroutinen über Funktionszeiger. Das kostet Platz für beide Varianten.
Wird der Speicher knapp, kommt ein Build-Schalter für nur eine Variante dazu.

**Farbe pro 8×8-Zelle.** `KC_setColor` färbt auf allen Modellen eine ganze
Zelle. Die feinere Farbauflösung des /4 (8×1) bleibt einer späteren
Erweiterung vorbehalten.

**Kacheln liegen im RAM oder im Programm.** `KC_loadTiles` merkt sich nur
Zeiger, es wird nichts kopiert.

**Joystick nur über das M008.** `KC_getJoystick` liest dessen PIO (Port 90h).
Die Tastatur überträgt immer nur eine Taste; echte gleichzeitige Eingabe
zweier Spieler geht deshalb nur mit dem Joystick.

## Hardwarepunkte, die zuerst zu klären sind

1. Aufbau des Bildspeichers (IRM) beim /2 und /3 und beim /4, Ein- und
   Ausblenden des IRM (*).
2. Sichere Modellerkennung (*).
3. Bildtakt am CTC für `KC_waitFrame`, ohne die Interrupts von CAOS zu stören (*).
4. Freier RAM-Bereich, Ladeadresse und Stack unter CAOS (*).
5. ~~KCC-Kopf und Menüwort für den Programmstart.~~ Geklärt: `01_hello` läuft
   in JKCEMU 1.0 (`emu/jkcemu-1.0.jar`) auf KC85/2, /3 und /4.

## IX und Interrupts

SDCC benutzt IX als Rahmenzeiger, die CAOS-Interruptroutinen greifen aber über
IX+d auf ihre Variablen zu (IX = 01F0h). `KClib/src/irq.s` legt deshalb beim
Programmstart jeden belegten Vektor 01E2h–01EEh auf eine Hülle um, die IX
setzt, und stellt die Vektoren beim Programmende wieder her.

Test: `tests/irq` (in JKCEMU auf /2, /3, /4 bestanden; die Gegenprobe
`NOIRQ.KCC` ohne Hülle zeigt auf dem /3 Speicherfehler).

Regeln für die Bibliothek:

- Direkte CAOS-Aufrufe setzen IX selbst (siehe `caos.s`).
- Setzt ein Programm oder ein CAOS-Aufruf später eigene Interruptvektoren, muss
  deren Routine IX selbst sichern.

## Bildausgabe (Stand)

`KC_init`, `KC_clear`, `KC_setColor`, `KC_print` und `KC_waitKey` sind fertig
(`examples/02_text`). Das Bild wurde in JKCEMU auf /2, /3 und /4 pixelgenau
geprüft. Damit sind die Hardwarepunkte 1 und 2 geklärt.

- IRM: Port 88h, Bit 2. CAOS ruft Programme mit eingeblendetem IRM auf, der
  vorherige Zustand muss erhalten bleiben.
- /4: Farbebene über Port 84h, Bit 1; CAOS führt die Portkopie in 01F1h.
- Modell: Der /4 wird an der Hardware erkannt. /2 und /3 werden nur an der Lage
  des CAOS-Zeichensatzes unterschieden.
- Zeichensatz: der von CAOS (Zeiger in B7A6h), nur 20h–5Fh. Er sieht je nach
  Modell leicht anders aus.

## Kacheln (Stand)

`KC_loadTiles` (bis zu 4 Blöcke) und `KC_setTile` sind fertig, `tools/png2kc.py`
erzeugt Kacheldaten aus PNG-Dateien (`examples/03_tiles`). Pixelgenau in JKCEMU
auf /2, /3, /4 geprüft.

Tempo: Die Schreibroutinen und `KC_setTile` liegen in Assembler
(`KClib/src/blit.s`). Zeit in JKCEMU vom Programmstart bis zum Warten auf die
Taste:

| Beispiel | Modell | nur C | Schreiben in ASM | `KC_setTile` in ASM |
|---|---|---|---|---|
| `03_tiles` | /2, /3 | 3,7 s | 1,4 s | 1,0 s |
| `03_tiles` | /4 | 3,4 s | 1,6 s | 1,1 s |
| `02_text` | /2, /3 | 1,0 s | 0,5 s | 0,5 s |
| `02_text` | /4 | 1,4 s | 0,8 s | 0,8 s |

`KC_print` liegt ebenfalls in Assembler (`KClib/src/text.s`, `tests/text`).
Gemessen mit vollem Schirm: je Zeichen 678 statt 945 Takte auf /2 und /3,
470 statt 745 auf dem /4.

Die Bildfunktionen setzen freigegebene Interrupts voraus: Sie sperren sie mit
DI und geben sie mit EI wieder frei.

## Eingabe und Bildtakt (Stand)

`KC_waitFrame`, `KC_getKey`, `KC_getKeyPressed` sind fertig (`examples/04_move`,
`tests/input`), in JKCEMU auf /2, /3, /4 geprüft. Hardwarepunkt 3 ist damit
geklärt: CTC-Kanal 2 (Port 8Eh) zählt den Bildtakt ohnehin mit, die Bibliothek
liest nur den Zähler und programmiert nichts um. 250 Bilder dauern rund 5 s.

Tastencode: 01FDh (0 nach dem Loslassen). Beim Programmende wartet `crt0` auf
das Loslassen und verwirft die Taste, damit sie nicht in der CAOS-Eingabe
landet.

## Ton (Stand)

`KC_tone`, `KC_setVolume`, `KC_silence` sind fertig (`examples/05_sound`,
`tests/sound`). CTC-Kanal 0 (rechts) und 1 (links), Frequenz = Takt /
(32 × Teiler). Die Lautstärke steht invertiert in Port 89h, Bit 4–1, und gilt
für beide Kanäle. CTC-Kanal 2 bleibt unberührt (`KC_waitFrame`). `crt0`
schaltet den Ton beim Programmende ab und stellt die Lautstärke wieder her.

Geprüft sind in JKCEMU die Perioden der CTC-Ausgänge und die Portbits, nicht
der Höreindruck.

## Musik und Effekte (Stand)

`KC_playMusic`, `KC_playEffect`, `KC_stopMusic` und `KC_soundUpdate` sind fertig
(`KClib/src/music.c`, `examples/10_melodie`, `tests/music`; Tonfolge in JKCEMU
auf /2, /3, /4 geprüft). Der Abspieler läuft nicht im Interrupt: Das Programm
ruft `KC_soundUpdate` einmal je Bild auf. Dauert ein Durchlauf länger als ein
Bild, wird die Musik entsprechend langsamer.

## Sprites (Stand)

`KC_drawSprite` / `KC_eraseSprite` sind fertig (`examples/06_sprite`,
`tests/sprite`): XOR, bis 32 Pixel breit, pixelweise Position, rechts und unten
abgeschnitten. In JKCEMU pixelgenau auf /2, /3, /4 geprüft.
`png2kc.py --sprite` erzeugt die Daten.

Ein Sprite 16×16 einmal zeichnen (gemessen in CPU-Takten; ein Bild hat rund
35 000):

| Verschiebung (x & 7) | /3 | /4 |
|---|---|---|
| 0 | 13 100 | 8 300 |
| 4 | 21 900 | 16 600 |
| 7 | 27 700 | 22 500 |

Bewegen heißt zweimal zeichnen und dauert damit oft länger als ein Bild. Der
größte Anteil ist das Verschieben zur Laufzeit; vorverschobene Daten würden es
sparen (mehr Speicher).

## Bildseiten des /4 (Stand)

`KC_setDrawPage` und `KC_showPage` sind fertig (`examples/07_pages`,
`tests/pages`). Port 84h: Bit 0 angezeigte Seite, Bit 2 Seite für
CPU-Zugriffe; die CAOS-Kopie in 01F1h wird mitgeführt. Der Bereich ab A800h mit
den CAOS-Variablen bleibt immer in Seite 0. `crt0` stellt beim Programmende die
vorherige Seite wieder ein. Auf /2 und /3 ohne Wirkung.

Bei Doppelpufferung muss das Programm die Spritepositionen je Seite merken,
siehe `07_pages`.

## Punkte, Linien, Kreise (Stand)

`KC_plot`, `KC_line`, `KC_circle` und `KC_setPlotMode` (setzen, löschen, XOR)
schreiben direkt in den Bildspeicher, ohne Kopie im RAM (`examples/09_grafik`,
`tests/plot`; in JKCEMU auf /2, /3, /4 pixelgenau). Bresenham. Linien, die ganz im Bild liegen, schreiben in Assembler Adresse und
Bitmaske fort; die Schleife wird vor jeder Linie im RAM angepasst
(selbstverändernder Code, läuft also nicht aus einem ROM). Linien, die rechts
hinausgehen, laufen langsamer über `kc_pset`. Gemessen an flachen Linien: rund
190 Takte je Pixel auf /2 und /3, rund 130 auf dem /4, also etwa 9000 bzw.
13 000 Pixel je Sekunde (vorher rund 750 bzw. 580 Takte).

## Module und Größe

Jede Datei in `KClib/src` ist ein Modul in `kclib.lib`; gelinkt wird nur, was
das Programm benutzt (`HELLO` rund 350 Byte, `07_pages` rund 2,8 KByte). Neue
Funktionen, die nicht jeder braucht, gehören deshalb in eine eigene Datei.

## Code in ROM-Bänken (Stand)

Eine C-Datei mit `#pragma codeseg CODE_n` liegt in Bank n (1..15) des M049,
Aufrufe von außen gehen über `__banked`; im Makefile `CODEBANKS = n`.
`KClib/src/bankcall.s` liefert dem SDCC-Trampolin `get_bank`/`set_bank`,
`mkbanks.py --code n` legt die Bänke vor die Daten. In einer Code-Bank nur
`KC_bankRead` benutzen (stellt die Bank wieder her). Test: `tests/bankcode`
(in JKCEMU auf /2, /3, /4 bestanden). `tests/rom` startet ein ROM-Image in
JKCEMU und prüft Speicherzellen.

`KC_scrollUp(top, bottom)` schiebt Textzeilen nach oben (nur Pixel).

## Reihenfolge

1. `crt0`, `ihx2kcc.py` und ein leeres Programm, das in JKCEMU startet und
   zu CAOS zurückkehrt.
2. `KC_clear` und `KC_print` für /2 und /3, danach /4.
3. Kacheln und Farben.
4. Tastatur und `KC_waitFrame`.
5. Sprites, Ton, Seitenumschaltung.
