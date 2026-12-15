#!/usr/bin/env python3
"""Wrap a static i386 ELF32 executable in an ATL2S A2EX v1 container."""
import argparse
import pathlib
import struct

HEADER_FORMAT = "<4sHHIHHIQQII20s"
HEADER_SIZE = struct.calcsize(HEADER_FORMAT)


def crc32c(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0x82F63B78 if (crc & 1) else 0)
    return (~crc) & 0xFFFFFFFF


def validate_elf32(elf: bytes) -> None:
    if len(elf) < 52 or elf[:7] != b"\x7fELF\x01\x01\x01":
        raise ValueError("input is not a little-endian ELF32 executable")
    e_type, e_machine = struct.unpack_from("<HH", elf, 16)
    if e_type != 2 or e_machine != 3:
        raise ValueError("expected static ELF32 ET_EXEC for EM_386")
    phoff = struct.unpack_from("<I", elf, 28)[0]
    ehsize, phentsize, phnum = struct.unpack_from("<HHH", elf, 40)
    if ehsize < 52 or phentsize < 32 or phnum == 0:
        raise ValueError("invalid ELF program-header table")
    if phoff > len(elf) or phnum > (len(elf) - phoff) // phentsize:
        raise ValueError("ELF program-header table is out of bounds")
    for i in range(phnum):
        p = phoff + i * phentsize
        p_type = struct.unpack_from("<I", elf, p)[0]
        if p_type in (2, 3):
            raise ValueError("dynamic linking and PT_INTERP are unsupported")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path, help="static i386 ELF32 file")
    parser.add_argument("output", type=pathlib.Path, help="output .a2ex file")
    args = parser.parse_args()

    payload = args.input.read_bytes()
    validate_elf32(payload)
    payload_crc = crc32c(payload)
    header = struct.pack(
        HEADER_FORMAT,
        b"A2EX", 1, 0, HEADER_SIZE, 1, 1, 0,
        HEADER_SIZE, len(payload), payload_crc, 0, bytes(20)
    )
    header_crc = crc32c(header)
    header = struct.pack(
        HEADER_FORMAT,
        b"A2EX", 1, 0, HEADER_SIZE, 1, 1, 0,
        HEADER_SIZE, len(payload), payload_crc, header_crc, bytes(20)
    )
    args.output.write_bytes(header + payload)
    print(f"Created {args.output} ({len(header) + len(payload)} bytes, i386 A2EX v1)")


if __name__ == "__main__":
    main()
