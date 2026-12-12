#!/usr/bin/env python3
"""Erzeugt die Beispieldaten: 29 Baenke mit pruefbarem Muster.
Zusammen mit Bank 0 sind das 480 KByte, so viel kann das Pico-Modul."""
import sys

with open(sys.argv[1], "wb") as f:
    for bank in range(1, 30):
        data = bytearray((i ^ (i >> 8) ^ (bank * 5)) & 0xFF for i in range(0x4000))
        text = f"DIES IST BANK {bank:2}".encode() + b"\0"
        data[:len(text)] = text
        f.write(data)
