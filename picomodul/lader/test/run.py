#!/usr/bin/env python3
"""Baut das Attrappen-ROM und testet den Lader in JKCEMU auf KC85/2, /3, /4.

Braucht emu/jkcemu-1.0.jar, JDK, SDCC, gebaute examples/01_hello und 08_bank.
Bilder und Dateien landen in build/test/.
"""
import os
import shutil
import struct
import subprocess
import sys

LADER = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(LADER))
OUT = os.path.join(LADER, "build", "test")
JAR = os.path.join(ROOT, "emu", "jkcemu-1.0.jar")


def kcc(name, load, code, start=None):
    header = bytearray(128)
    header[0:11] = name.ljust(8).encode("ascii") + b"KCC"
    header[16] = 2 if start is None else 3
    header[17:23] = struct.pack("<HHH", load, load + len(code), start or 0)
    with open(os.path.join(OUT, name + ".KCC"), "wb") as f:
        f.write(bytes(header) + code + bytes(-len(code) % 128))


def main():
    os.makedirs(OUT, exist_ok=True)
    shutil.copy(os.path.join(ROOT, "examples", "01_hello", "build", "HELLO.KCC"), OUT)
    kcc("AUTO", 0x0200, bytes([0x3E, 0x5A, 0x32, 0x00, 0x03, 0xC9]), start=0x0200)
    kcc("ZUHOCH", 0xC000, bytes(16))
    kcc("HOCH", 0x6000, bytes(range(1, 201)))
    image = os.path.join(OUT, "BANK.ROM")
    shutil.copy(os.path.join(ROOT, "examples", "08_bank", "build", "BANK.rom"), image)
    # 18 Eintraege: zwei Seiten
    names = ["HELLO.KCC", "AUTO.KCC", "ZUHOCH.KCC", "HOCH.KCC", "BANK.ROM"] + ["HELLO.KCC"] * 13
    files = " ".join(f"build/test/{n}" for n in names)
    rom = os.path.join(LADER, "build", "mock.rom")
    for old in (rom, os.path.join(LADER, "build", "mock.s")):
        if os.path.exists(old):
            os.remove(old)
    subprocess.run(["make", "-C", LADER, "mock", f"MOCKFILES={files}"], check=True)
    subprocess.run(["javac", "-cp", JAR, "-d", OUT,
                    os.path.join(LADER, "test", "LaderTest.java")], check=True)

    appdata = os.path.join(OUT, "appdata")
    os.makedirs(os.path.join(appdata, "jkcemu"), exist_ok=True)
    failed = False
    for system in sys.argv[1:] or ["KC85_2", "KC85_3", "KC85_4"]:
        prefix = f"jkcemu.{system.lower()}.module."
        entries = {
            "jkcemu.system": system,
            "jkcemu.version": "1.0",
            prefix + "count": "2",
            prefix + "08.name": "M025",
            prefix + "08.file": rom,
            # die Attrappe meldet nach MOUNT diesen Schacht
            prefix + "0C.name": "M049",
            prefix + "0C.file": image,
        }
        with open(os.path.join(appdata, "jkcemu", "prf_standard.xml"), "w") as f:
            f.write('<?xml version="1.0" encoding="UTF-8"?>\n'
                    '<!DOCTYPE properties SYSTEM "http://java.sun.com/dtd/properties.dtd">\n<properties>')
            f.write("".join(f'<entry key="{k}">{v}</entry>' for k, v in entries.items()))
            f.write("</properties>\n")
        print(f"--- {system}", flush=True)
        result = subprocess.run(
            ["java", f"-Duser.home={appdata}", "-cp", JAR + os.pathsep + OUT,
             "LaderTest", system, OUT],
            env=dict(os.environ, APPDATA=appdata), timeout=500,
            capture_output=True, text=True)
        print("".join(l + "\n" for l in result.stdout.splitlines()
                      if l.startswith(("ok", "FEHLER"))) + result.stderr[-2000:], end="")
        failed |= result.returncode != 0
    sys.exit(failed)


if __name__ == "__main__":
    main()
