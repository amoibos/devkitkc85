#ifndef KCLIB_H
#define KCLIB_H

/* ---- System ---- */
#define KC_MODEL_2  2
#define KC_MODEL_3  3
#define KC_MODEL_4  4

/* Vor allen Bildfunktionen einmal aufrufen. */
void KC_init(void);
unsigned char KC_getModel(void);

/* ---- Bild: direkt in den Bildspeicher, x 0..39, y 0..31 ---- */
/* fg 0..15, bg 0..7 */
#define KC_COLOR(fg, bg)  ((unsigned char)(((fg) << 3) | (bg)))

void KC_clear(unsigned char color);
void KC_setColor(unsigned char x, unsigned char y, unsigned char color);
/* Zeichen 20h..5Fh; Kleinbuchstaben werden gross ausgegeben.
   Die Farbe der Zellen bleibt, am Zeilenende wird abgeschnitten. */
void KC_print(unsigned char x, unsigned char y, const char *text);

/* Schiebt die Zellenzeilen top..bottom um eine Zeile nach oben, unten wird
   eine leere Zeile frei. Nur die Pixel, die Farben bleiben stehen. */
void KC_scrollUp(unsigned char top, unsigned char bottom);

/* ---- Bildseiten, nur KC85/4 (auf /2 und /3 ohne Wirkung) ---- */
/* page 0 oder 1. Alle Zeichenfunktionen schreiben auf die Zeichenseite.
   Seite 1 hat nach dem Start undefinierten Inhalt: erst KC_clear. Beim
   Programmende wird wieder die Seite von vorher eingestellt. */
void KC_setDrawPage(unsigned char page);
void KC_showPage(unsigned char page);      /* am besten nach KC_waitFrame */

/* ---- Kacheln: 8x8 Pixel, 8 Byte, hoechstes Bit links ---- */
#define KC_TILE_BLOCKS  4

/* Meldet count Kacheln als Nummern first.. an. Es wird nur der Zeiger gemerkt.
   Bis zu KC_TILE_BLOCKS Bloecke; gleiches first ersetzt den Block. */
void KC_loadTiles(const unsigned char *tiles, unsigned char first,
                  unsigned char count);
/* Unbekannte Nummern werden nicht gezeichnet. Die Farbe bleibt. */
void KC_setTile(unsigned char x, unsigned char y, unsigned char tile);

/* ---- Software-Sprites: x in Pixeln 0..319, y 0..255 ---- */
#define KC_SPRITE_MAX_WIDTH  4          /* Bytes, also 32 Pixel */

typedef struct {
    unsigned char width;                /* Breite in Bytes (Pixel / 8) */
    unsigned char height;               /* Hoehe in Zeilen */
    const unsigned char *data;          /* zeilenweise, hoechstes Bit links */
} KC_sprite;

/* Verknuepft das Sprite per XOR mit dem Bild: zweimal an derselben Stelle
   gezeichnet, ist der Hintergrund wieder da. Die Farben bleiben die der
   Zellen. Rechts und unten wird abgeschnitten. */
void KC_drawSprite(unsigned int x, unsigned char y, const KC_sprite *sprite);
#define KC_eraseSprite(x, y, sprite)  KC_drawSprite((x), (y), (sprite))

/* ---- Punkte, Linien, Kreise: x in Pixeln 0..319, y 0..255 ---- */
/* Die Farben bleiben die der Zellen. Was ausserhalb liegt, entfaellt. */
#define KC_PLOT_SET    0                /* Voreinstellung */
#define KC_PLOT_CLEAR  1
#define KC_PLOT_XOR    2                /* zweimal zeichnen stellt wieder her */

void KC_setPlotMode(unsigned char mode);
void KC_plot(unsigned int x, unsigned char y);
void KC_line(unsigned int x0, unsigned char y0,
             unsigned int x1, unsigned char y1);
/* Kreis in Pixeln; die Pixel des KC85 sind annaehernd quadratisch. */
void KC_circle(unsigned int x, unsigned char y, unsigned char radius);

/* ---- Bildtakt (etwa 50 pro Sekunde) ---- */
void KC_waitFrame(void);

/* ---- Ton: zwei Rechteckkanaele, gemeinsame Lautstaerke ---- */
#define KC_RIGHT  0                 /* CTC-Kanal 0 */
#define KC_LEFT   1                 /* CTC-Kanal 1 */

/* Teiler zu einer Frequenz in Hz (14..20000). Frequenz = 54688 / Teiler;
   der KC85/4 klingt wegen seines Takts gut 1 % hoeher. */
#define KC_DIVIDER(hz)  ((unsigned int)((54688UL + (hz) / 2) / (hz)))

/* Teiler 1..4096; 0 schaltet den Kanal ab. Der Ton laeuft weiter, bis er
   geaendert wird. Ueber 256 wird der Teiler auf Vielfache von 16 gerundet. */
void KC_tone(unsigned char channel, unsigned int divider);
void KC_setVolume(unsigned char volume);     /* 0 = stumm .. 15 */
void KC_silence(void);                       /* beide Kanaele aus */

/* ---- Musik und Soundeffekte im Bildtakt ---- */
typedef struct {
    unsigned int divider;               /* wie bei KC_tone, 0 = Pause */
    unsigned char frames;               /* Dauer in Bildern, 1..255 */
} KC_note;

#define KC_NOTE(hz, frames)  { KC_DIVIDER(hz), (frames) }
#define KC_REST(frames)      { 0, (frames) }
#define KC_END               { 0, 0 }   /* Ende der Liste */
#define KC_LOOP              { 1, 0 }   /* von vorn, nur bei Musik */

/* Je Kanal eine Notenliste; sie muss bestehen bleiben, solange sie spielt.
   Gleiche Toene hintereinander verschmelzen, dann eine kurze Pause setzen. */
void KC_playMusic(unsigned char channel, const KC_note *notes);
void KC_stopMusic(void);
/* Der Effekt uebernimmt den Kanal; die Musik laeuft stumm weiter und ist
   danach wieder zu hoeren. Ein neuer Effekt ersetzt den alten. */
void KC_playEffect(unsigned char channel, const KC_note *notes);
/* Einmal je Bild aufrufen, sonst passiert nichts. */
void KC_soundUpdate(void);

/* ---- Eingabe: Tastencodes von CAOS, Buchstaben als Grossbuchstaben ---- */
#define KC_KEY_NONE   0x00
#define KC_KEY_BRK    0x03
#define KC_KEY_LEFT   0x08
#define KC_KEY_RIGHT  0x09
#define KC_KEY_DOWN   0x0A
#define KC_KEY_UP     0x0B
#define KC_KEY_ENTER  0x0D
#define KC_KEY_SPACE  0x20

/* Gerade gehaltene Taste. Es gibt immer nur eine. */
unsigned char KC_getKey(void);
/* Nur beim Wechsel auf eine neue Taste, sonst 0. Je Bild einmal abfragen. */
unsigned char KC_getKeyPressed(void);
void KC_waitKey(void);

/* ---- Joystick am Modul M008, unabhaengig von der Tastatur ---- */
#define KC_JOY_UP     0x01
#define KC_JOY_DOWN   0x02
#define KC_JOY_LEFT   0x04
#define KC_JOY_RIGHT  0x08
#define KC_JOY_FIRE   0x30              /* beide Knoepfe */

/* Gedrueckte Richtungen und Knoepfe als Bits, ohne Modul immer 0. */
unsigned char KC_getJoystick(void);

/* ---- Textausgabe ueber CAOS an der Cursorposition ---- */
void KC_putchar(char c);
void KC_puts(const char *text);

/* ---- Grosse ROMs: segmentiertes Modul M049, 32 Baenke zu 16 KByte ---- */
/* Fenster 4000h..7FFFh. Programm, Daten und Stack muessen unterhalb bleiben. */
#define KC_BANK_SIZE    0x4000u
#define KC_BANK_WINDOW  ((const unsigned char *)0x4000)

/* Nach KC_init aufrufen. Sucht das Modul in Schacht 08 und 0C, blendet Bank 0
   ein (beim /4 anstelle des RAM bei 4000h). Rueckgabe: Schacht oder 0. */
unsigned char KC_openBanks(void);
/* Vor dem Programmende aufrufen: Modul aus, RAM wie vorher. */
void KC_closeBanks(void);
void KC_setBank(unsigned char bank);        /* 0..31, nur nach KC_openBanks */
/* Kopiert aus dem ROM, auch ueber Bankgrenzen. Die Bank bleibt umgeschaltet. */
void KC_bankCopy(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length);
/* Wie KC_bankCopy, danach ist wieder die Bank von vorher eingeblendet. */
void KC_bankRead(void *dst, unsigned char bank, unsigned int offset,
                 unsigned int length);

/* ---- Programmcode in ROM-Baenken ----
   Eine C-Datei mit  #pragma codeseg CODE_n  liegt in ROM-Bank n (1..15). Was
   von aussen gerufen wird, bekommt den Zusatz __banked; im Makefile gibt
   CODEBANKS die hoechste Nummer an. Dort darf KC_setBank/KC_bankCopy nicht
   gerufen werden, nur KC_bankRead. KC_openBanks muss vorher gelaufen sein. */

#endif
