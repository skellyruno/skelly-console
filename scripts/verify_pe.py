"""Inspect Windows x64 GUI PE headers without running the binary."""
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
if len(data) < 256 or data[:2] != b"MZ":
    raise SystemExit("Not a Windows executable")
pe, = struct.unpack_from("<I", data, 0x3C)
if pe < 64 or pe + 96 > len(data) or data[pe:pe + 4] != b"PE\x00\x00":
    raise SystemExit("Invalid PE header")
machine, = struct.unpack_from("<H", data, pe + 4)
kind, = struct.unpack_from("<H", data, pe + 24)
subsystem, = struct.unpack_from("<H", data, pe + 24 + 68)
if (machine, kind, subsystem) != (0x8664, 0x20B, 2):
    raise SystemExit(f"Expected x64 GUI PE32+: {machine:#x}, {kind:#x}, {subsystem}")
print("Verified Windows x64 GUI PE32+")
