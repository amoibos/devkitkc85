#!/usr/bin/env python3
"""Erzeugt die Platine des Pico-Moduls. Mit dem Python von KiCad aufrufen.

  mkpcb.py place    kcpico.kicad_pcb und kcpico.dsn (fuer den Autorouter)
  mkpcb.py route    kcpico.ses vom Autorouter uebernehmen, Masseflaechen
  mkpcb.py export   Regelpruefung und Fertigungsdaten in pcbway/

Netzliste und Platzierung stehen nur hier. Steckerflaechen und Umriss sind aus
dem M037-Nachbau von boert uebernommen (MIT, siehe LICENSE.M037).
"""
import csv
import os
import shutil
import subprocess
import sys
import tempfile

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
BOARD = os.path.join(HERE, "kcpico.kicad_pcb")
LIBS = os.path.join(os.path.dirname(os.path.dirname(sys.executable)),
                    "share", "kicad", "footprints")
ORIGIN = (89.8, 32.5)           # Nullpunkt wie im M037

# Umriss relativ zum Nullpunkt, der Stecker liegt bei negativem y
OUTLINE = [(0, 0), (0, -9.5), (0.5, -10), (74.5, -10), (75, -9.5), (75, 0),
           (94.75, 0), (94.75, 87.5), (90, 87.5), (90, 112.5), (-15, 112.5),
           (-15, 87.5), (-19.75, 87.5), (-19.75, 0)]
HOLES = [(-4.75, 7.5), (79.75, 7.5), (-4.75, 97.25), (79.75, 97.25)]

# Kontakt -> Netz; A liegt auf der Unterseite, B oben
EDGE = {
    "1A": "GND", "1B": "GND", "2A": "GND", "2B": "GND",
    "4A": "DB7", "4B": "DB6", "5A": "DB5", "5B": "DB4",
    "6A": "DB3", "6B": "DB2", "7A": "DB1", "7B": "DB0",
    "8A": "WR", "8B": "RD", "9A": "MREQ", "9B": "IORQ",
    "10A": "IEKETTE", "10B": "IEKETTE",
    "11A": "AB14", "11B": "AB15", "12A": "AB12", "12B": "AB13",
    "13A": "AB10", "13B": "AB11", "14A": "AB8", "14B": "AB9",
    "16A": "AB6", "16B": "AB7", "17A": "AB4", "17B": "AB5",
    "18A": "AB2", "18B": "AB3", "19A": "AB0", "19B": "AB1",
    "21A": "TAKT", "21B": "GND",
    "24A": "MEO", "24B": "MEI", "26A": "MAD",
    "29A": "+5V_KC", "29B": "+5V_KC",
}

# WeAct RP2350B Core Board: GPIO wie in firmware/src/pins.h. GPIO 40-47 sind nicht
# 5-V-fest, 0 (PSRAM), 23 (Taster) und 25 (LED) sind auf dem Board belegt.
GPIO = {**{1 + i: f"AB{i}" for i in range(16)},
        17: "MREQ", 18: "IORQ", 19: "RD", 20: "WR", 21: "MAD", 22: "MEI",
        24: "MEO",
        **{32 + i: f"DB{i}" for i in range(8)}}

# Stiftleisten des Boards laut Massbild des Herstellers, Bauteilseite, USB links.
# Je Reihe 15 Pins; Zahl = GPIO, Text = Netz oder None (frei).
BOARD_WIDTH = 41.402
ROWS = [  # Abstand von der Oberkante, Belegung von links
    (1.53, ["GND", "GND", None, None, 46, 44, 42, 40, 38, 36, 34, 32, 30, 28, 26]),
    (4.07, ["GND", None, None, 47, 45, 43, 41, 39, 37, 35, 33, 31, 29, 27, 25]),
    (37.09, ["+5V_B", "GND", 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24]),
    (39.63, [None, "GND", None, 1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23]),
]

# Bezeichner, Wert, Footprint, x, y, Drehung, Netze
PARTS = [
    # trennt den 5-V-Pin des Boards vom Schacht, falls USB noch steckt
    ("D1", "1N5817", ("Diode_THT", "D_DO-41_SOD81_P10.16mm_Horizontal"),
     -4, 48, 270, {1: "+5V_B", 2: "+5V_KC"}),
]


def point(x, y):
    return pcbnew.VECTOR2I_MM(ORIGIN[0] + x, ORIGIN[1] + y)


class Builder:
    def __init__(self):
        self.board = pcbnew.NewBoard(BOARD)
        self.nets = {}

    def net(self, name):
        if name not in self.nets:
            self.nets[name] = pcbnew.NETINFO_ITEM(self.board, name)
            self.board.Add(self.nets[name])
        return self.nets[name]

    def footprint(self, ref, value, fp, x, y):
        fp.SetReference(ref)
        if not str(fp.GetFPID().GetLibItemName()):     # eigene Bauteile
            fp.SetFPID(pcbnew.LIB_ID("kcpico", ref))
        fp.SetValue(value)
        fp.Value().SetVisible(False)
        self.board.Add(fp)
        fp.SetPosition(point(x, y))
        return fp

    def pad(self, fp, number, x, y, size, attribute, layers, drill=0):
        pad = pcbnew.PAD(fp)
        pad.SetNumber(str(number))
        pad.SetAttribute(attribute)
        pad.SetShape(pcbnew.PAD_SHAPE_RECTANGLE if str(number) == "1"
                     or attribute == pcbnew.PAD_ATTRIB_SMD else pcbnew.PAD_SHAPE_CIRCLE)
        pad.SetSize(pcbnew.VECTOR2I_MM(*size))
        if drill:
            pad.SetDrillSize(pcbnew.VECTOR2I_MM(drill, drill))
        pad.SetLayerSet(layers)
        fp.Add(pad)
        pad.SetPosition(point(x, y))
        return pad

    def edge_connector(self):
        fp = self.footprint("J1", "KC85 Modulschacht", pcbnew.FOOTPRINT(self.board), 0, 0)
        fp.Reference().SetVisible(False)
        for name, net in EDGE.items():
            layers = pcbnew.LSET()
            top = name.endswith("B")
            layers.AddLayer(pcbnew.F_Cu if top else pcbnew.B_Cu)
            layers.AddLayer(pcbnew.F_Mask if top else pcbnew.B_Mask)
            pin = int(name[:-1])
            pad = self.pad(fp, name, 75 - 2.5 * pin, -6.5, (1.5, 6.5),
                           pcbnew.PAD_ATTRIB_SMD, layers)
            pad.SetNet(self.net(net))

    def pico(self, x, y):
        """WeAct RP2350B, um 90 Grad gedreht: USB nach vorn (+y)."""
        fp = self.footprint("U1", "WeAct RP2350B 16MB", pcbnew.FOOTPRINT(self.board), x, y)
        number = 0
        for offset, row in ROWS:
            for column, what in enumerate(row):
                number += 1
                u = 1.71 + 2.54 * column
                pad = self.pad(fp, number, x + offset, y + BOARD_WIDTH - u, (1.7, 1.7),
                               pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD.PTHMask(), drill=1.0)
                net = GPIO.get(what) if isinstance(what, int) else what
                if net:
                    pad.SetNet(self.net(net))
        w, h = 41.148, BOARD_WIDTH
        for a, b in (((0, 0), (w, 0)), ((w, 0), (w, h)), ((w, h), (0, h)), ((0, h), (0, 0)),
                     ((16, h), (16, h - 7)), ((16, h - 7), (25, h - 7)),
                     ((25, h - 7), (25, h))):
            line = pcbnew.PCB_SHAPE(fp, pcbnew.SHAPE_T_SEGMENT)
            line.SetLayer(pcbnew.F_SilkS)
            line.SetStart(point(x + a[0], y + a[1]))
            line.SetEnd(point(x + b[0], y + b[1]))
            line.SetWidth(pcbnew.FromMM(0.15))
            fp.Add(line)

    def outline(self):
        for a, b in zip(OUTLINE, OUTLINE[1:] + OUTLINE[:1]):
            line = pcbnew.PCB_SHAPE(self.board, pcbnew.SHAPE_T_SEGMENT)
            line.SetStart(point(*a))
            line.SetEnd(point(*b))
            line.SetLayer(pcbnew.Edge_Cuts)
            line.SetWidth(pcbnew.FromMM(0.1))
            self.board.Add(line)
        for x, y in HOLES:
            hole = pcbnew.PCB_SHAPE(self.board, pcbnew.SHAPE_T_CIRCLE)
            hole.SetCenter(point(x, y))
            hole.SetEnd(point(x + 1.25, y))
            hole.SetLayer(pcbnew.Edge_Cuts)
            hole.SetWidth(pcbnew.FromMM(0.1))
            self.board.Add(hole)

    def text(self, text, x, y):
        item = pcbnew.PCB_TEXT(self.board)
        item.SetText(text)
        item.SetPosition(point(x, y))
        item.SetLayer(pcbnew.F_SilkS)
        item.SetTextSize(pcbnew.VECTOR2I_MM(1.5, 1.5))
        item.SetTextThickness(pcbnew.FromMM(0.25))
        self.board.Add(item)


def place():
    b = Builder()
    b.outline()
    b.edge_connector()
    b.pico(17, 70)
    for ref, value, (lib, name), x, y, angle, nets in PARTS:
        fp = pcbnew.FootprintLoad(os.path.join(LIBS, lib + ".pretty"), name)
        if fp is None:
            sys.exit(f"Footprint fehlt: {lib}:{name}")
        b.footprint(ref, value, fp, x, y)
        fp.SetOrientationDegrees(angle)
        found = set()
        for pad in fp.Pads():
            net = nets.get(int(pad.GetNumber())) if pad.GetNumber().isdigit() else None
            if net:
                pad.SetNet(b.net(net))
                found.add(int(pad.GetNumber()))
        missing = {n for n, v in nets.items() if v} - found
        if missing:
            sys.exit(f"{ref}: Anschluesse fehlen: {missing}")
    b.text("KC85 Pico-Modul", 0, 77)              # freie Flaeche links
    b.text("Rev B", 0, 81)
    b.text("WeAct RP2350B 16MB", 37.5, 98.5)
    b.text("USB", 37.5, 102)

    settings = b.board.GetDesignSettings()
    settings.m_CopperEdgeClearance = pcbnew.FromMM(0.2)
    default = settings.m_NetSettings.GetDefaultNetclass()
    default.SetClearance(pcbnew.FromMM(0.6))      # Bahnen nicht zu dicht
    default.SetTrackWidth(pcbnew.FromMM(0.3))
    default.SetViaDiameter(pcbnew.FromMM(0.7))
    default.SetViaDrill(pcbnew.FromMM(0.35))

    pcbnew.SaveBoard(BOARD, b.board)
    if not pcbnew.ExportSpecctraDSN(b.board, os.path.join(HERE, "kcpico.dsn")):
        sys.exit("DSN-Export fehlgeschlagen")
    print(f"{len(PARTS) + 2} Bauteile, {len(b.nets)} Netze")


def labels(board):
    """Damit die nackte Platine nicht verkehrt herum eingesteckt wird."""
    # die Seitenangabe steht je Lage dort, wo keine Leiterbahnen liegen
    for layer, side, side_x in ((pcbnew.F_SilkS, "OBEN", -8), (pcbnew.B_SilkS, "UNTEN", 80)):
        # Kontakt 29 (+5 V) liegt bei x = 2,5, Kontakte 1 und 2 (GND) bei 70..72,5
        for text, x, y, size in (("+5V", 9, 3, 2.5), ("GND", 71, 3, 2.5), (side, side_x, 24, 4)):
            item = pcbnew.PCB_TEXT(board)
            item.SetText(text)
            item.SetPosition(point(x, y))
            item.SetLayer(layer)
            item.SetMirrored(layer == pcbnew.B_SilkS)
            item.SetTextSize(pcbnew.VECTOR2I_MM(size, size))
            item.SetTextThickness(pcbnew.FromMM(size / 7))
            board.Add(item)


def template(cli):
    """Draufsicht im Massstab 1:1 zum Ausdrucken und Ausschneiden."""
    board = pcbnew.LoadBoard(BOARD)             # nur im Speicher ergaenzt
    line = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
    line.SetLayer(pcbnew.Dwgs_User)
    line.SetStart(point(-12.5, 125))
    line.SetEnd(point(87.5, 125))
    line.SetWidth(pcbnew.FromMM(0.3))
    board.Add(line)
    note = pcbnew.PCB_TEXT(board)
    note.SetText("Diese Linie muss 100 mm lang sein. Mit 100 % drucken, nicht anpassen.")
    note.SetPosition(point(37.5, 130))
    note.SetLayer(pcbnew.Dwgs_User)
    note.SetTextSize(pcbnew.VECTOR2I_MM(2.5, 2.5))
    board.Add(note)
    with tempfile.TemporaryDirectory() as folder:
        copy = os.path.join(folder, "schablone.kicad_pcb")
        pcbnew.SaveBoard(copy, board)
        subprocess.run([cli, "pcb", "export", "pdf", "--mode-single", "--scale", "1", "--black-and-white",
                        "-l", "F.Mask,F.SilkS,Dwgs.User,Edge.Cuts",
                        "-o", os.path.join(HERE, "schablone_1zu1.pdf"), copy], check=True)


def pour(board):
    """Masseflaechen oben und unten, nicht zwischen den Steckerkontakten."""
    net = board.FindNet("GND")
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        zone = pcbnew.ZONE(board)
        zone.SetLayer(layer)
        zone.SetNet(net)
        zone.SetLocalClearance(pcbnew.FromMM(0.5))
        zone.SetMinThickness(pcbnew.FromMM(0.25))
        zone.SetThermalReliefGap(pcbnew.FromMM(0.3))
        zone.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.5))
        corners = zone.Outline()
        corners.NewOutline()
        for x, y in ((-19.75, 0.3), (94.75, 0.3), (94.75, 112.5), (-19.75, 112.5)):
            corners.Append(point(x, y))
        board.Add(zone)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())


def route():
    board = pcbnew.LoadBoard(BOARD)
    if not pcbnew.ImportSpecctraSES(board, os.path.join(HERE, "kcpico.ses")):
        sys.exit("SES-Import fehlgeschlagen")
    labels(board)
    pour(board)
    pcbnew.SaveBoard(BOARD, board)


# Bezeichner -> Vorschlag fuer das Bauteil
PARTS_INFO = {"D1": "1N5817, DO-41"}


def bom(path):
    with open(path, "w", newline="", encoding="utf-8") as f:
        out = csv.writer(f)
        out.writerow(["Designator", "Qty", "Value", "Package", "Description"])
        for ref, value, (_, name), *_ in PARTS:
            out.writerow([ref, 1, value, name, PARTS_INFO[ref]])
        out.writerow(["U1", 1, "WeAct RP2350B Core Board 16 MByte", "2 x (2x15), 2,54 mm",
                      "von Hand, mit Stiftleisten"])


def export():
    cli = os.path.join(os.path.dirname(sys.executable), "kicad-cli.exe")
    out = os.path.join(HERE, "pcbway")
    gerber = os.path.join(out, "gerber")
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(gerber)
    subprocess.run([cli, "pcb", "drc", "--severity-error", "--exit-code-violations",
                    "-o", os.path.join(out, "drc.txt"), BOARD], check=True)
    with open(os.path.join(out, "drc.txt"), encoding="utf-8") as f:
        if "[unconnected_items]" in f.read():
            sys.exit("Es sind noch Verbindungen offen, siehe pcbway/drc.txt")
    subprocess.run([cli, "pcb", "export", "gerbers", "-l",
                    "F.Cu,B.Cu,F.Mask,B.Mask,F.SilkS,B.SilkS,Edge.Cuts",
                    "-o", gerber + os.sep, BOARD], check=True)
    subprocess.run([cli, "pcb", "export", "drill", "--format", "excellon",
                    "--excellon-separate-th", "-o", gerber + os.sep, BOARD], check=True)
    shutil.make_archive(os.path.join(out, "kcpico_gerber"), "zip", gerber)
    bom(os.path.join(out, "kcpico_bom.csv"))
    template(cli)


if __name__ == "__main__":
    steps = {"place": place, "route": route, "export": export}
    if len(sys.argv) == 2 and sys.argv[1] in steps:
        steps[sys.argv[1]]()
    else:
        sys.exit(__doc__)
