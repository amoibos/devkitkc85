# Pico-Modul für KC85/2, /3, /4: Konzept

Ein Steckmodul mit einem RP2350B-Board (16 MByte Flash), das KC-Programme
aus dem Flash lädt.
Stand: Entwurf, noch nichts gebaut oder getestet.

Kennzeichnung: **[H]** steht im KC85/4-Systemhandbuch, **(*)** ist Annahme oder
Entwurfsentscheidung und vor dem Platinenentwurf zu prüfen.

## 1. Funktionsumfang

Stufe 1: Das Modul ist ein 8-KByte-ROM mit dem Menüwort `PICO`. `PICO` listet die
KCC-Dateien im Flash und lädt die gewählte ins RAM.

Die Dateien kommen per USB auf das Modul: Der Pico meldet sich am PC als
Laufwerk (TinyUSB + FatFs, gut 15 MByte frei) (*).

Große ROM-Images als segmentiertes Modul: Abschnitt 7.
Später möglich: RAM-Erweiterung, SD-Karte.

Bedienung:

```
SWITCH 2 0       nur /3 und /4: BASIC-ROM von C000h abschalten
SWITCH 8 C1      Modul in Schacht 08 auf C000h einblenden
MENU             "PICO" erscheint
PICO
```

Module sind nach dem Einschalten abgeschaltet, das `SWITCH` ist daher nötig.
Das interne BASIC-ROM hat Vorrang vor dem Modul (in JKCEMU beobachtet).

## 2. Was der KC vorgibt

- **Modulsteuerung [H]:** I/O-Adresse mit `C = 80h`, `B = Steckplatz` (08h, 0Ch).
  Lesen liefert das Strukturbyte, Schreiben setzt das Steuerbyte.
- **Steuerbyte [H]:** Bit 0 = aktiv, Bit 1 = Schreibfreigabe, die höheren Bits
  je nach Modul (Basisadresse, Segment).
- **Priorität [H]:** `MEI` ist High, wenn kein höher priorisiertes Modul gerade
  überträgt. `MEO` geht an das nächste Modul. Schacht 08 hat Vorrang vor 0C.
- **Menü [H]:** `7F 7F "NAME" 01` vor dem Code. Gesucht wird ab C000h durch den
  ganzen Adressraum. Epilog `00` ruft mit abgeschaltetem IRM auf, `01` mit.
- **Strom je Modul [H]:** 300 mA an +5 V.

## 3. Hardware

### Bausteine (Rev B)

| Teil | Zweck |
|---|---|
| WeAct RP2350B Core Board, 16 MByte | Rechner und Dateispeicher |
| 1N5817 | +5 V vom Schacht an den 5-V-Pin des Boards |

Mehr Bauteile gibt es nicht: Abblockkondensatoren sitzen auf dem Board, und ob
ein KC dranhängt, erkennt die Firmware an `/MREQ`.

Der RP2350 ist an den verwendeten GPIOs 5-V-fest, solange er versorgt ist. Alle
Signale hängen deshalb direkt am Bus (*). Platine und Fertigungsdaten:
`picomodul/pcb/`.

### GPIO-Belegung

| GPIO | Signal |
|---|---|
| 1–16 | A0–A15 |
| 17–21 | /MREQ, /IORQ, /RD, /WR, /MAD |
| 22 / 24 | MEI / MEO |
| 32–39 | D0–D7 |

### Steckverbinder Modulschacht

Direktstecker, 2 × 29 Kontakte. Quelle ist der KiCad-Nachbau
[M037](https://github.com/boert/KC85__M037_segmented_ROM) (Pad-Netze der
Platine), also ein Drittprojekt und **noch nicht nachgemessen**.

| Pin | A | B | Pin | A | B |
|---|---|---|---|---|---|
| 1 | GND | GND | 16 | AB6 | AB7 |
| 2 | GND | GND | 17 | AB4 | AB5 |
| 3 | – | – | 18 | AB2 | AB3 |
| 4 | DB7 | DB6 | 19 | AB0 | AB1 |
| 5 | DB5 | DB4 | 20 | – | – |
| 6 | DB3 | DB2 | 21 | TAKT | GND |
| 7 | DB1 | DB0 | 22 | – | – |
| 8 | /WR | /RD | 23 | – | – |
| 9 | /MREQ | /IORQ | 24 | MEO | MEI |
| 10 | IEO | IEI | 25 | – | – |
| 11 | AB14 | AB15 | 26 | /MAD | – |
| 12 | AB12 | AB13 | 27 | – | – |
| 13 | AB10 | AB11 | 28 | – | – |
| 14 | AB8 | AB9 | 29 | +5 V | +5 V |
| 15 | – | – | | | |

„–“ heißt: Das M037 nutzt den Kontakt nicht. Ob dort am Schacht etwas anliegt
(z. B. `/M1`, `/RESET`, `/WAIT`, weitere Spannungen), ist offen. Der Entwurf
kommt ohne diese Signale aus. `IEI` und `IEO` sind auf dem M037 verbunden.

`/MAD` ist das Auswahlsignal des Schachts. Laut Service-Anleitung KC85/4 bildet
das Grundgerät `/MAD8` und `/MADC` aus dem Modul-Adresssignal und AB10. Das
Modul muss die Steckplatznummer in `B` also nicht selbst dekodieren.

Platine: Der Footprint des M037 hat einen Umriss von 114,5 × 122,5 mm; Maße und
Kontaktraster vor der Fertigung aus der KiCad-Datei übernehmen und mit einem
Originalmodul vergleichen.

Der hintere EXPANSION-INTERFACE-Stecker (Systemhandbuch Bild 9) ist anders
belegt und hat keine 5 V.

## 4. Firmware RP2350B

Zwei Betriebsarten, danach gewählt, ob `/MREQ` schaltet, also ein Z80 arbeitet.
Ändert sich das, startet der Pico neu (*).

| | im KC | ohne KC (nur USB) |
|---|---|---|
| Core 1 | Busschleife | aus |
| Core 0 | Kommandos des Laders | USB-Laufwerk, FatFs |
| Flash | nur lesen | beschreiben |

Dateien kopieren geht also nur bei ausgeschaltetem KC oder gezogenem Modul.

- Die Busschleife, das Lader-ROM und das ROM-Image liegen im RAM, der Rest des
  Programms bleibt im Flash.
- Bei 1,75 MHz (*) bleiben beim Befehlsholen grob 800 ns, bei 150 MHz also rund
  120 Takte. PIO erst, wenn Messungen das verlangen.

```
Schleife:
  warte auf /MREQ oder /IORQ
  Adresse lesen
  io80  = /IORQ und /MAD aktiv
  rom   = /MREQ aktiv, aktiv-Bit, A15..A13 = Basis
  ioPK  = /IORQ aktiv, aktiv-Bit, A0..A7 = Modul-Port
  wenn Treffer und MEI = 1:
      MEO = 0
      /RD: Byte treiben, bis /RD inaktiv
      /WR: Byte übernehmen
  sonst MEO = MEI
```

Gelesen oder geschrieben wird nur, wenn `/RD` oder `/WR` aktiv ist. Damit bleibt
die Interruptquittung (`/IORQ` ohne beides) unbeantwortet, auch ohne `/M1`.
Ohne `/RESET` verlässt sich das Modul darauf, dass CAOS die Module beim Reset
abschaltet (*). Zeitverhalten von `/MAD` am Gerät messen (*).

Strukturbyte: zunächst `F7h` (wie M025 USER PROM 8K [H]), damit sich das Modul
wie ein bekanntes ROM-Modul verhält. Basisadresse aus Bit 7–5 des Steuerbytes,
`C1h` ergibt C000h (*).

### Stand der Firmware

Code in `picomodul/firmware/`. Enthalten: Lader-ROM an Port 80h und C000h,
Kommandos INFO, DIR, OPEN, READ, MOUNT, Mapper wie M049, USB-Laufwerk (1 MByte für die Firmware, 15 MByte
FAT; `*.KCC` und `*.ROM` im Hauptverzeichnis). Das Programm läuft ganz aus dem RAM.

```
make          build/kcpico.uf2 (BOOT halten, Datei auf RP2350 kopieren)
make test     Logik auf dem PC: ROM, Ports, Kommandos, Dateisystem
```

**Auf Hardware noch nicht gelaufen:** Busschleife (`bus.c`), Flash (`disk.c`) und
USB (`usb.c`) sind nur übersetzt. ROM-Images gehen bis **480 KByte** (30 Segmente, SRAM).

## 5. Protokoll zwischen Z80 und Pico (*)

Zwei I/O-Ports, nur bei aktivem Modul. Vorschlag `40h`/`41h`; Kollisionen mit
anderen Modulen sind noch zu prüfen.

| Port | Schreiben | Lesen |
|---|---|---|
| 40h | Kommando | Status |
| 41h | Parameter | Daten |

Der Parameter wird vor dem Kommando geschrieben.

Status: Bit 0 = beschäftigt, Bit 1 = Daten bereit, Bit 7 = Fehler.

| Kommando | Parameter | Antwort über 41h |
|---|---|---|
| 01h INFO | | `'P' 'K'`, Protokollversion |
| 02h DIR | Seite | Dateien gesamt, Einträge der Seite (max. 16), je 12 Byte: Name 8, Typ 3, Attribut |
| 03h OPEN | Index | 128 Byte KCC-Kopf |
| 04h READ | | nächster Block, 128 Byte; Anzahl folgt aus dem Kopf |
| 05h MOUNT | Index | `00`: kein ROM-Image. Sonst `01`, Steckplatz, Adresse der Startroutine |

Ablauf: Kommando schreiben, Status pollen bis Bit 0 = 0, Daten lesen. Weil der
Z80 pollt, ist kein `/WAIT` nötig.

## 6. Lader auf dem KC

Code in `picomodul/lader/`: `loader.s` (Bedienung und KCC), `port.s` (Zugriff
auf den Pico), `mkrom.py` (ROM-Abbild und Datei-Attrappe).

```
make            build/lader.rom   für die Hardware
python test/run.py                Test in JKCEMU auf /2, /3, /4
```

- 8-KByte-ROM ab C000h, Menüwort `PICO`, Epilog `01` (IRM bleibt an, damit die
  CAOS-Ausgabe funktioniert).
- Keine eigenen Variablen, nur Register und CAOS-Stack; IX bleibt unberührt.
- Geladen wird nur nach **0200h–7FFFh**. Ab 8000h liegt der Bildspeicher.
  Programme dorthin zu laden wäre eine spätere Erweiterung.
- Jedes Byte wird zurückgelesen; fehlt dort RAM, bricht der Lader ab.
- KCC-Kopf: Byte 16 = Anzahl Adressen, ab 17 Anfang, Ende (letzte Adresse + 1)
  und bei 3 die Startadresse, die dann angesprungen wird.
- Ohne Startadresse geht es zurück ins Menü; das Menüwort des Programms
  eintippen.
- Grenze: BASIC-Programme und nachladende Programme gehen damit nicht.

Der Test benutzt statt `port.s` die Attrappe. **`port.s` ist ungetestet**, weil
es den Pico noch nicht gibt.

## 7. Mapper: große ROMs

Ziel: Programme bauen, die größer als der RAM sind. Dazu braucht es keine
anderen Pins, nur Firmware.

### Vorbild: segmentierte PROM-Module M045–M049

Wir bilden diese Module nach, statt etwas Eigenes zu erfinden. JKCEMU kennt
sie, damit lässt sich ohne Hardware entwickeln. Die Bitbelegung ist aus
JKCEMU 1.0 abgelesen, **nicht** an einem echten Modul geprüft.

| Typ | Strukturbyte | Größe | Segmente | Segmentnummer im Steuerbyte (niedrigstes Bit zuerst) |
|---|---|---|---|---|
| M045 | 70h | 32 KByte | 4 × 8K | Bit 4, 5 |
| M046 | 71h | 64 KByte | 8 × 8K | Bit 2, 4, 5 |
| M047 | 72h | 128 KByte | 16 × 8K | Bit 2–5 |
| M048 | 73h | 256 KByte | 16 × 16K | Bit 2–5 |
| **M049** | **74h** | **512 KByte** | **32 × 16K** | **Bit 1–5** |

Bei allen: Bit 0 = aktiv, Bit 6–7 = Basisadresse (0000h, 4000h, 8000h, C000h).

**Empfehlung: M049.** Größte Variante, und die Segmentnummer liegt
zusammenhängend: `Steuerbyte = Basis | (Segment << 1) | 1`.

### Speicheraufteilung eines großen Programms (*)

```
0200h-3FFFh   Hauptprogramm im RAM (auf allen Modellen vorhanden)
4000h-7FFFh   Fenster ins ROM, 16 KByte: Daten, Level, Grafik, Überlagerungen
8000h-BFFFh   Bildspeicher
```

Steuerbyte für Segment n bei 4000h: `41h | (n << 1)`. C000h taugt für 16K nicht,
weil ab E000h CAOS liegt. Beim /4 muss vorher der interne RAM bei 4000h
abgeschaltet werden (`SWITCH 4 0`); `KC_openBanks` macht das selbst.

Umschalten:

```
ld   bc, #0x0880        ; Port 80h, Schacht 08
out  (c), a             ; A = Steuerbyte
```

Der umschaltende Code darf nicht im Fenster liegen. CAOS führt eine Kopie der
Steuerbytes; wer direkt ausgibt, umgeht sie.

### Starten eines ROM-Images

1. `PICO` zeigt neben KCC-Dateien auch ROM-Images.
2. Der Lader sendet für jede Auswahl `MOUNT`. Bei einem Image lädt der Pico es
   ins SRAM und nennt den Steckplatz, den er beim letzten `SWITCH` gesehen hat.
3. Der Lader kopiert eine kurze Routine nach 3F80h, denn sein eigenes ROM
   verschwindet gleich. Sie schaltet den internen RAM bei 4000h ab und das
   Modul mit `41h` ein. Bei diesem Zugriff wird der Pico zum M049 (74h).
4. Die Startroutine im Image kopiert das Hauptprogramm ins RAM und springt
   hinein.

Image-Format (`tools/mkbanks.py`): Segment 0 beginnt mit `"KCROM"`, Ladeadresse,
Länge, Startadresse, dann Menüwort, Startroutine und Hauptprogramm. Daten ab
Segment 1. Weil das Menüwort im ROM liegt, startet ein Image auch ohne Pico-Lader:
`SWITCH 4 0` (nur /4), `SWITCH 8 41`, Menüwort. Zurück zum Lader geht es per
Reset am Pico oder durch Aus- und Einschalten (offen, wie der Pico einen KC-Reset
erkennt, weil `/RESET` am Schacht nicht nachgewiesen ist).

### Firmware (*)

- Bis 480 KByte liegt das ganze Image im SRAM (gebaut).
- Größer (offen): direkt aus dem Flash (XIP). Ein Cache-Fehlzugriff muss in das
  Lesefenster passen: **messen, bevor man das einbaut.**

### Mehr als 512 KByte

Das Steuerbyte ist damit voll. Erst falls nötig: eigenes Bankregister auf einem
I/O-Port (16K-Bänke, bis 4 MByte). Das läuft dann nur auf diesem Modul und
nicht in JKCEMU.

### devkit-Unterstützung

Vorhanden: `KC_openBanks`, `KC_setBank`, `KC_bankCopy`, `KC_closeBanks` in der
KClib, `tools/mkbanks.py` und `examples/08_bank` (480 KByte). Mit
`python tests/bank/run.py` in JKCEMU auf /2, /3, /4 bestanden: als KCC geladen
und direkt aus dem ROM gestartet.

Offen: Code in Bänken (SDCC `__banked`), Images über 480 KByte.

## 8. Reihenfolge

| Schritt | Fertig, wenn |
|---|---|
| 1. Schachtbelegung nachmessen | Tabelle am Gerät bestätigt, auch die „–“-Kontakte |
| 2. Lader gegen Datei-Attrappe | erledigt, siehe Abschnitt 6 |
| 3. Steckbrett: nur Port 80h | `SWITCH` zeigt `F7` und das Steuerbyte |
| 4. Festes ROM ausliefern | `PICO` erscheint im Menü, /2, /3, /4 |
| 5. Ports, Flash und USB | alle Beispiele aus `examples/` laden und laufen |
| 6. Platine | Dauertest mit zweitem Modul im anderen Schacht |

Vor Schritt 3 ohne KC prüfen (Logikanalysator): Beim Einschalten und Booten
treibt das Modul weder Datenbus noch Steuerleitungen.

## Quellen

- [KC85/4-Systemhandbuch](http://www.kc85emu.de/Download/KC854-Systemhandbuch.pdf):
  2.2.3, 2.2.5, 3.3.1, 3.4
- [KiCad-Projekt M037](https://github.com/boert/KC85__M037_segmented_ROM/tree/main/Platine/KiCad-Projekt)
- Service-Anleitungen (Text ausgewertet, ohne Stromlaufpläne):
  [KC85/3](https://www.sax.de/~zander/kc85/doku/kc853serv.pdf),
  [KC85/4](https://www.sax.de/~zander/kc85/doku/kc854serv.pdf),
  [KC85/4, andere Ausgabe](https://oldcrap.org/wp-content/uploads/2023/04/robotron-kc85-4-service-manual-german.pdf)
