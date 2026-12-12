# Platine des Pico-Moduls, Rev B

**Ungetestet.** Noch nie gefertigt oder gesteckt. Die Belegung des Modulschachts
stammt aus einem fremden Projekt und ist nicht nachgemessen.

Board: **WeAct RP2350B Core Board, 16 MByte**
([Unterlagen](https://github.com/WeActStudio/WeActStudio.RP2350BCoreBoard)).
Der Bus hängt direkt an den GPIOs. Rev A (RP2040 mit Pegelwandlern) steht im
Git, Commit `0c9fd83`.

Stecker und Umriss: [M037-Nachbau von boert](https://github.com/boert/KC85__M037_segmented_ROM),
MIT-Lizenz (`LICENSE.M037`). Die Schaltung steht als Netzliste in `mkpcb.py`,
einen KiCad-Schaltplan gibt es nicht.

## Bestellen bei PCBWay

`pcbway/kcpico_gerber.zip` hochladen. Von Hand zu löten sind nur das Board
und die Diode D1 (`pcbway/kcpico_bom.csv`).

| Punkt | Wert |
|---|---|
| Lagen | 2 |
| Größe | 114,5 × 122,5 mm |
| Dicke | 1,6 mm, vorher mit einem Originalmodul vergleichen |
| Kupfer | 35 µm |
| Oberfläche | ENIG; für die Steckerkontakte besser „Gold fingers“ (Hartgold) |
| Anfasen der Goldfinger | ja |
| Menge | Mindestmenge |

## Vor dem Bestellen

`schablone_1zu1.pdf` mit 100 % drucken (Kontrolllinie 100 mm) und ausschneiden.
Die Seite mit dem Board ist **OBEN** und muss dorthin zeigen, wohin bei einem
Originalmodul die Bauteile zeigen. Verkehrt eingesteckt liegen 5 V und GND
vertauscht an.

1. Am Schacht GND (Kontakte 1, 2) und +5 V (29) nachmessen.
2. Layout 1:1 drucken und mit einem Originalmodul vergleichen: Zunge,
   Kontaktlage, Befestigungslöcher, Gehäuse.
3. Das Board auf den Ausdruck legen: zwei Leisten 2×15, äußere Reihen 38,1 mm
   auseinander, USB nach vorn. Die Modulblende braucht dafür einen Ausschnitt.

## Vor dem ersten Einstecken

- Zwischen +5 V und GND am Stecker auf Kurzschluss prüfen.
- Zuerst ohne KC über USB flashen (`../firmware`).

## Risiken

- Die 5-V-Festigkeit des RP2350 gilt nur, solange er versorgt ist. Beim
  Einschalten treibt der KC die Leitungen, bevor der Spannungsregler oben ist.
- Keine Sicherung: ein Kurzschluss auf der Platine trifft die 5 V des KC.
- Die Erkennung des KC an `/MREQ` ist ungetestet.
- Ausgangsart von `MEO` am Schacht ist nicht geprüft (hier: 3,3 V Gegentakt).
- Bus-Timing der Firmware.

## Neu erzeugen

Mit dem Python von KiCad 10, dazwischen
[freerouting 1.9.0](https://github.com/freerouting/freerouting/releases/tag/v1.9.0):

```
python mkpcb.py place
java -jar freerouting-1.9.0.jar -de kcpico.dsn -do kcpico.ses -mp 100
python mkpcb.py route
python mkpcb.py export
```

`place` verwirft die vorhandenen Leiterbahnen.
