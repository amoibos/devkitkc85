#!/usr/bin/env python3
"""rom2c.py lader.rom lader_rom.c - das Lader-ROM als C-Feld."""
import sys

with open(sys.argv[1], "rb") as f:
    rom = f.read()
if len(rom) != 8192:
    sys.exit(f"{sys.argv[1]}: 8192 Byte erwartet, {len(rom)} gelesen")
with open(sys.argv[2], "w", newline="\n") as f:
    f.write('#include "module.h"\n\nuint8_t lader_rom[ROM_SIZE] = {\n')
    for i in range(0, len(rom), 16):
        f.write("    " + "".join(f"0x{b:02X}," for b in rom[i:i + 16]) + "\n")
    f.write("};\n")
