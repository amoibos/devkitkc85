#!/usr/bin/env python3
"""Packt Programm und Datendateien zu einem ROM-Image fuer das M049.

  mkbanks.py header [--code N] daten.h DATEI...            Lage der Daten als #define
  mkbanks.py image  [--code N PROG.ihx] spiel.rom PROG.KCC DATEI...  ROM-Image

Bank 0 enthaelt Kopf, Startroutine und Programm. Mit --code N folgt in den
Baenken 1..N der Programmcode aus der ihx-Datei, danach die Daten.
Eine Datei bis 16 KByte liegt immer ganz in einer Bank.
Start am KC: SWITCH 4 0 (nur /4), SWITCH 8 41, dann das Menuewort.
"""
import os
import re
import struct
import sys

from ihx2kcc import read_ihx

BANK = 0x4000
BANKS = 32
PICO_MAX = 480 * 1024   # groessere Images laedt das Pico-Modul nicht
WINDOW = 0x4000
RAM_END = 0x3E00        # darueber liegt der Stack


def code_banks(ihx, count):
    """Inhalt der Baenke 1..count; im Linker liegt Bank n bei n*10000h + 4000h."""
    banks = [bytearray(b"\xff" * BANK) for _ in range(count)]
    used = [0] * count
    for address, byte in read_ihx(ihx).items():
        if address < 0x10000:
            continue
        number, offset = address >> 16, (address & 0xFFFF) - WINDOW
        if not 1 <= number <= count or not 0 <= offset < BANK:
            sys.exit(f"Code bei {address:05X}h passt in keine Bank (--code {count})")
        banks[number - 1][offset] = byte
        used[number - 1] = max(used[number - 1], offset + 1)
    for number, size in enumerate(used, 1):
        print(f"Code-Bank {number}: {size} Byte")
    return b"".join(banks)


def layout(paths, code=0):
    """Liefert [(pfad, daten, adresse im Image)] und die Imagegroesse."""
    pos, result = BANK * (1 + code), []
    for path in paths:
        with open(path, "rb") as f:
            data = f.read()
        if len(data) <= BANK and pos % BANK + len(data) > BANK:
            pos += BANK - pos % BANK
        result.append((path, data, pos))
        pos += len(data)
    if pos > BANK * BANKS:
        sys.exit(f"Daten passen nicht: {pos} von {BANK * BANKS} Byte")
    return result, pos


def header(out, paths, code=0):
    with open(out, "w", newline="\n") as f:
        f.write("/* erzeugt von mkbanks.py */\n")
        for path, data, pos in layout(paths, code)[0]:
            name = re.sub(r"\W", "_", os.path.splitext(os.path.basename(path))[0]).upper()
            f.write(f"#define {name}_BANK    {pos // BANK}\n"
                    f"#define {name}_OFFSET  0x{pos % BANK:04X}u\n"
                    f"#define {name}_SIZE    {len(data)}ul\n")


def image(out, kcc, paths, code=0, ihx=None):
    with open(kcc, "rb") as f:
        raw = f.read()
    load, end = struct.unpack_from("<HH", raw, 17)
    program = raw[128:128 + end - load]
    if end > RAM_END:
        sys.exit(f"Programm endet bei {end:04X}h, erlaubt ist {RAM_END:04X}h")
    mark = program.index(b"\x01", 2)        # Ende des Menueworts
    if program[:2] != b"\x7f\x7f":
        sys.exit("Programm beginnt nicht mit einem Menuewort")
    menu, start = program[:mark + 1], load + mark + 1
    stub_at = 11 + len(menu)
    program_at = stub_at + 14
    boot = (b"KCROM" + struct.pack("<HHH", load, len(program), start) + menu
            + struct.pack("<BHBHBH", 0x21, WINDOW + program_at, 0x11, load,
                          0x01, len(program))
            + b"\xed\xb0" + struct.pack("<BH", 0xC3, start) + program)
    if len(boot) > BANK:
        sys.exit("Programm passt nicht in Bank 0")
    files, size = layout(paths, code)
    rom = bytearray(b"\xff" * (-(-size // BANK) * BANK))
    rom[:len(boot)] = boot
    if code:
        rom[BANK:BANK * (1 + code)] = code_banks(ihx, code)
    for _, data, pos in files:
        rom[pos:pos + len(data)] = data
    with open(out, "wb") as f:
        f.write(rom)
    print(f"{out}: {len(rom) // 1024} KByte")
    if len(rom) > PICO_MAX:
        print(f"WARNUNG: mehr als {PICO_MAX // 1024} KByte, das Pico-Modul kann das nicht laden",
              file=sys.stderr)


if __name__ == "__main__":
    args = sys.argv[1:]
    code, ihx = 0, None
    if len(args) > 3 and args[1] == "--code":
        code = int(args[2])
        if args[0] == "image":
            ihx = args[3]
            del args[3]
        del args[1:3]
    if len(args) >= 2 and args[0] == "header":
        header(args[1], args[2:], code)
    elif len(args) >= 3 and args[0] == "image":
        image(args[1], args[2], args[3:], code, ihx)
    else:
        sys.exit(__doc__)
