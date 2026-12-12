#!/usr/bin/env python3
"""Hilfen zum Bauen des Lader-ROMs.

  mkrom.py mock aus.s DATEI...       Datenquelle als Attrappe im ROM
                                     (*.KCC, *.ROM; ein ROM-Image muss dabei
                                     als M049 in Schacht 0C stecken)
  mkrom.py bin ein.ihx aus.rom       8-KByte-Abbild ab C000h
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "tools"))
from ihx2kcc import read_ihx  # noqa: E402

PAGE = 16
POINTER = 0x3F00  # nur Attrappe: Lesezeiger im RAM
IMAGE_SLOT = 0x0C


def db(data):
    return "".join("        .db     " + ", ".join(f"0x{b:02X}" for b in data[i:i + 12]) + "\n"
                   for i in range(0, len(data), 12))


def entry(path):
    name = os.path.splitext(os.path.basename(path))[0].upper()
    image = is_image(path)
    return name[:8].ljust(8).encode("ascii") + (b"ROM\1" if image else b"KCC\0")


def is_image(path):
    return path.upper().endswith(".ROM")


def mount(path):
    """Antwort auf MOUNT wie in der Firmware (cmd.c)."""
    if not is_image(path):
        return bytes([0])
    with open(path, "rb") as f:
        head = f.read(64)
    address = 0x4000 + head.index(1, 13) + 1
    return bytes([1, IMAGE_SLOT, address & 0xFF, address >> 8])


def mock(out, paths):
    pages = [paths[i:i + PAGE] for i in range(0, len(paths), PAGE)] or [[]]
    files = list(dict.fromkeys(paths))
    text = f"""        .module mock
        .globl  pk_cmd, pk_byte
        POINTER = 0x{POINTER:04X}
        .area   _CODE
pk_cmd:
        push    de
        push    hl
        ld      hl, #info
        cp      #1
        jr      Z, set
        cp      #4                      ; READ: Zeiger laeuft weiter
        jr      Z, ok
        ld      hl, #dirs
        cp      #2
        jr      Z, index
        ld      hl, #mounts
        cp      #5
        jr      Z, index
        ld      hl, #files
index:
        ld      e, c
        ld      d, #0
        add     hl, de
        add     hl, de
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ex      de, hl
set:
        ld      (POINTER), hl
ok:
        pop     hl
        pop     de
        or      a
        ret
pk_byte:
        push    hl
        ld      hl, (POINTER)
        ld      a, (hl)
        inc     hl
        ld      (POINTER), hl
        pop     hl
        ret
info:
        .ascii  "PK"
        .db     1
"""
    text += "dirs:\n" + "".join(f"        .dw     dir{i}\n" for i in range(len(pages)))
    for i, page in enumerate(pages):
        text += f"dir{i}:\n" + db(bytes([len(paths), len(page)]) + b"".join(map(entry, page)))
    text += "files:\n" + "".join(f"        .dw     file{files.index(p)}\n" for p in paths)
    text += "mounts:\n" + "".join(f"        .dw     mount{files.index(p)}\n" for p in paths)
    for i, path in enumerate(files):
        text += f"mount{i}:\n" + db(mount(path))
        if is_image(path):
            text += f"file{i}:\n"
            continue
        with open(path, "rb") as f:
            text += f"file{i}:\n" + db(f.read())
    with open(out, "w", newline="\n") as f:
        f.write(text)


def to_bin(ihx, out):
    memory = read_ihx(ihx)
    if min(memory) < 0xC000 or max(memory) >= 0xE000:
        sys.exit(f"ROM passt nicht in 8 KByte: {min(memory):04X}-{max(memory):04X}")
    with open(out, "wb") as f:
        f.write(bytes(memory.get(a, 0xFF) for a in range(0xC000, 0xE000)))
    print(f"{out}: {max(memory) - 0xC000 + 1} Byte belegt")


if __name__ == "__main__":
    if sys.argv[1] == "mock":
        mock(sys.argv[2], sys.argv[3:])
    else:
        to_bin(sys.argv[2], sys.argv[3])
