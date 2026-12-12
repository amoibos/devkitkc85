#!/usr/bin/env python3
"""Baut examples/08_bank und testet es in JKCEMU (M049) auf KC85/2, /3, /4."""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EXAMPLE = os.path.join(ROOT, "examples", "08_bank")
OUT = os.path.join(HERE, "build")
JAR = os.path.join(ROOT, "emu", "jkcemu-1.0.jar")


def main():
    subprocess.run(["make", "-C", EXAMPLE], check=True, stdout=subprocess.DEVNULL)
    appdata = os.path.join(OUT, "appdata")
    os.makedirs(os.path.join(appdata, "jkcemu"), exist_ok=True)
    subprocess.run(["javac", "-cp", JAR, "-d", OUT, os.path.join(HERE, "BankTest.java")], check=True)
    failed = False
    for system in sys.argv[1:] or ["KC85_2", "KC85_3", "KC85_4"]:
        prefix = f"jkcemu.{system.lower()}.module."
        entries = {
            "jkcemu.system": system,
            "jkcemu.version": "1.0",
            prefix + "count": "1",
            prefix + "08.name": "M049",
            prefix + "08.file": os.path.join(EXAMPLE, "build", "BANK.rom"),
        }
        with open(os.path.join(appdata, "jkcemu", "prf_standard.xml"), "w") as f:
            f.write('<?xml version="1.0" encoding="UTF-8"?>\n'
                    '<!DOCTYPE properties SYSTEM "http://java.sun.com/dtd/properties.dtd">\n<properties>')
            f.write("".join(f'<entry key="{k}">{v}</entry>' for k, v in entries.items()))
            f.write("</properties>\n")
        print(f"--- {system}", flush=True)
        result = subprocess.run(
            ["java", f"-Duser.home={appdata}", "-cp", JAR + os.pathsep + OUT, "BankTest",
             system, OUT, os.path.join(EXAMPLE, "build", "BANK.KCC")],
            env=dict(os.environ, APPDATA=appdata), timeout=400, capture_output=True, text=True)
        print("".join(l + "\n" for l in result.stdout.splitlines()
                      if l.startswith(("ok", "FEHLER"))) + result.stderr[-2000:], end="")
        failed |= result.returncode != 0
    sys.exit(failed)


if __name__ == "__main__":
    main()
