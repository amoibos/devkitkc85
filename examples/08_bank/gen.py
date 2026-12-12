#!/usr/bin/env python3
"""Creates the example data: 29 banks with a verifiable pattern.
Together with bank 0 that is 480 KB."""
import sys

with open(sys.argv[1], "wb") as f:
    for bank in range(1, 30):
        data = bytearray((i ^ (i >> 8) ^ (bank * 5)) & 0xFF for i in range(0x4000))
        text = f"THIS IS BANK {bank:2}".encode() + b"\0"
        data[:len(text)] = text
        f.write(data)
