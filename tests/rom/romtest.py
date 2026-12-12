#!/usr/bin/env python3
"""Testet ein ROM-Image in JKCEMU (M049) auf KC85/2, /3 und /4.

  romtest.py [--system KC85_2]... --out ORDNER SPIEL.rom SCHRITT...

Die Schritte stehen in RomTest.java.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
JAR = os.path.join(os.path.dirname(os.path.dirname(HERE)), "emu", "jkcemu-1.0.jar")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--system", action="append")
    parser.add_argument("--out", required=True)
    parser.add_argument("rom")
    parser.add_argument("steps", nargs="+")
    options = parser.parse_args()
    out = os.path.abspath(options.out)
    appdata = os.path.join(out, "appdata")
    os.makedirs(os.path.join(appdata, "jkcemu"), exist_ok=True)
    subprocess.run(["javac", "-cp", JAR, "-d", out, os.path.join(HERE, "RomTest.java")], check=True)
    failed = False
    for system in options.system or ["KC85_2", "KC85_3", "KC85_4"]:
        prefix = f"jkcemu.{system.lower()}.module."
        entries = {"jkcemu.system": system, "jkcemu.version": "1.0",
                   prefix + "count": "1", prefix + "08.name": "M049",
                   prefix + "08.file": os.path.abspath(options.rom)}
        with open(os.path.join(appdata, "jkcemu", "prf_standard.xml"), "w") as f:
            f.write('<?xml version="1.0" encoding="UTF-8"?>\n'
                    '<!DOCTYPE properties SYSTEM "http://java.sun.com/dtd/properties.dtd">\n<properties>'
                    + "".join(f'<entry key="{k}">{v}</entry>' for k, v in entries.items())
                    + "</properties>\n")
        print(f"--- {system}", flush=True)
        result = subprocess.run(
            ["java", f"-Duser.home={appdata}", "-cp", JAR + os.pathsep + out, "RomTest",
             system, out, *options.steps],
            env=dict(os.environ, APPDATA=appdata), timeout=500, capture_output=True, text=True)
        print("".join(l + "\n" for l in result.stdout.splitlines()
                      if l.startswith(("ok", "FEHLER"))) + result.stderr[-2000:], end="")
        failed |= result.returncode != 0
    sys.exit(failed)


if __name__ == "__main__":
    main()
