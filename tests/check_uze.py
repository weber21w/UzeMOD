#!/usr/bin/env python3
"""Check the deployable single-UZE layout and its executable/payload checksums."""
import struct
import sys
import zlib
from pathlib import Path

uze = Path(sys.argv[1]).read_bytes()
payload = Path(sys.argv[2]).read_bytes()
assert uze[:6] == b"UZEBOX", "missing UZE header"
program_size = struct.unpack_from("<I", uze, 8)[0]
dependency_size = struct.unpack_from("<I", uze, 0x195)[0]
assert 0 < program_size <= 61440, "program exceeds padded executable area"
assert len(uze) == 61952 + dependency_size, "incorrect final file length"
assert dependency_size == len(payload), "incorrect dependency length"
assert uze[61952:] == payload, "bundled MOD differs from source"
assert all(v == 255 for v in uze[512 + program_size:61952]), "incorrect padding"
assert zlib.crc32(uze[512:512 + program_size]) == struct.unpack_from("<I", uze, 0x14e)[0], "executable CRC mismatch"
print("PASS: padded single UZE, executable CRC, dependency length and exact bundled MOD")
