#!/usr/bin/env python3
"""Wandelt ein PNG in Kacheldaten (C-Header) fuer KClib um.

Das Bild wird zeilenweise in Kacheln zu 8x8 Pixeln zerlegt. Helle Pixel sind
Vordergrund, dunkle oder durchsichtige Pixel Hintergrund. Farben werden nicht
uebernommen, sie werden im Programm mit KC_setColor gesetzt. Braucht Pillow.

Mit --sprite wird das ganze Bild (Breite 8 bis 32) zu einem KC_sprite.
"""
import argparse

from PIL import Image


def tiles_from(path):
    image = Image.open(path).convert("RGBA")
    if image.width % 8 or image.height % 8:
        raise SystemExit("Breite und Hoehe muessen Vielfache von 8 sein")
    black = Image.new("RGBA", image.size, (0, 0, 0, 255))
    gray = Image.alpha_composite(black, image).convert("L")
    for top in range(0, image.height, 8):
        for left in range(0, image.width, 8):
            yield [
                sum(0x80 >> x for x in range(8)
                    if gray.getpixel((left + x, top + y)) >= 128)
                for y in range(8)
            ]


def sprite_lines(path, name):
    width, height = Image.open(path).size
    if width > 32 or height > 255:
        raise SystemExit("Sprite hoechstens 32 x 255 Pixel")
    columns = width // 8
    tiles = list(tiles_from(path))      # prueft auch die Groesse
    rows = [[tiles[(y // 8) * columns + c][y % 8] for c in range(columns)]
            for y in range(height)]
    lines = ["/* erzeugt von png2kc.py; braucht KClib.h */",
             "static const unsigned char %s_data[] = {" % name]
    lines += ["    " + " ".join("0x%02X," % b for b in row) for row in rows]
    lines += ["};",
              "static const KC_sprite %s = { %d, %d, %s_data };"
              % (name, columns, height, name)]
    return lines


def write(path, lines):
    with open(path, "w", newline="\n") as out:
        out.write("\n".join(lines) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("png")
    parser.add_argument("header")
    parser.add_argument("--name", default="tiles")
    parser.add_argument("--sprite", action="store_true")
    args = parser.parse_args()
    if args.sprite:
        write(args.header, sprite_lines(args.png, args.name))
        return
    tiles = list(tiles_from(args.png))
    macro = args.name.upper() + "_COUNT"
    lines = ["/* erzeugt von png2kc.py */",
             "#define %s %d" % (macro, len(tiles)),
             "static const unsigned char %s[%s * 8] = {" % (args.name, macro)]
    lines += ["    " + " ".join("0x%02X," % b for b in tile) for tile in tiles]
    lines.append("};")
    write(args.header, lines)


if __name__ == "__main__":
    main()
