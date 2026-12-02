"""Convert the static OPN patch in the supplied Furnace v99 instrument."""
import struct
import sys
from pathlib import Path


def convert(data):
    if data[:16] != b"-Furnace instr.-" or len(data) < 32:
        raise ValueError("missing Furnace instrument header")
    version, block = struct.unpack_from("<H2xI", data, 16)
    if version != 99 or data[block:block + 4] != b"INST":
        raise ValueError("expected a Furnace v99 INST block")
    if data[block + 8:block + 12] != b"\x63\x00\x01\x00":
        raise ValueError("expected an OPN instrument")
    start = data.index(b"\0", block + 12) + 1
    if len(data) < start + 8 + 4 * 32:
        raise ValueError("truncated FM parameters")
    alg, fb, fms, ams = data[start:start + 4]
    registers = [(0xb0, fb << 3 | alg), (0xb4, 0xc0 | ams << 4 | fms)]
    detune = (7, 6, 5, 0, 1, 2, 3, 4)
    # Furnace stores OPN operators in hardware register order (1, 3, 2, 4).
    for slot in range(4):
        pos = start + 8 + slot * 32
        am, ar, dr, mul, rr, sl, tl, _, rs, dt, sr, ssg = data[pos:pos + 12]
        if dt >= len(detune):
            raise ValueError("invalid operator detune")
        values = (detune[dt] << 4 | mul, tl, rs << 6 | ar, am << 7 | dr,
                  sr, sl << 4 | rr, ssg & 15)
        for group, value in enumerate(values):
            registers.append((0x30 + group * 16 + slot * 4, value))
    rows = [f"    {{0x{reg:02x}, 0x{value:02x}}}," for reg, value in registers]
    return "static const uint8_t tone[][2] = {\n" + "\n".join(rows) + "\n};\n"


if __name__ == "__main__":
    try:
        Path(sys.argv[2]).write_text(convert(Path(sys.argv[1]).read_bytes()))
    except (OSError, ValueError) as error:
        sys.exit(f"{sys.argv[1]}: {error}")
