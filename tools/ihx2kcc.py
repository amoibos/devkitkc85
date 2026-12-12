#!/usr/bin/env python3
"""Converts an Intel hex file of SDCC into a KCC file."""
import argparse
import struct


def read_ihx(path):
    memory = {}
    base = 0                    # record type 4: upper 16 address bits (code banks)
    with open(path) as f:
        for line in f:
            if not line.startswith(":"):
                continue
            record = bytes.fromhex(line[1:].strip())
            if sum(record) & 0xFF:
                raise ValueError("checksum error in " + path)
            count, addr, kind = record[0], (record[1] << 8) | record[2], record[3]
            if kind == 1:
                break
            if kind == 0:
                for i, byte in enumerate(record[4:4 + count]):
                    memory[base + addr + i] = byte
            elif kind == 4:
                base = (record[4] << 8 | record[5]) << 16
    return memory


def to_kcc(memory, name):
    memory = {a: b for a, b in memory.items() if a < 0x10000}  # banks: mkbanks.py
    load, end = min(memory), max(memory) + 1
    header = bytearray(128)
    header[0:11] = name.upper()[:8].ljust(8).encode("ascii") + b"KCC"
    header[16] = 2  # start and end only, no autostart
    header[17:21] = struct.pack("<HH", load, end)  # end = last address + 1
    data = bytes(memory.get(a, 0) for a in range(load, end))
    return bytes(header) + data + bytes(-len(data) % 128)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ihx")
    parser.add_argument("kcc")
    parser.add_argument("--name", required=True)
    args = parser.parse_args()
    with open(args.kcc, "wb") as out:
        out.write(to_kcc(read_ihx(args.ihx), args.name))
