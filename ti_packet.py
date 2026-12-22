"""Read the uncompressed single-program TI files emitted by ld-tigcc."""

import re
from dataclasses import dataclass
from struct import pack_into, unpack_from


def valid_name(name: str) -> bool:
    """The SDK supports an ASCII subset of AMS variable names."""
    return re.fullmatch(r"[a-zA-Z][a-zA-Z0-9_]{0,7}", name) is not None


@dataclass(frozen=True)
class Program:
    name: str
    code: bytes  # All loaded bytes, including data, excluding the relocation table.
    relocations: tuple[tuple[int, int], ...]  # (site, target), both relative to entry.

    def relocate(self, base: int) -> bytes:
        if base < 0 or base % 2 or base + len(self.code) > 0xFFFFFFFF:
            raise ValueError("invalid 68000 load address")
        image = bytearray(self.code)
        for site, target in self.relocations:
            pack_into(">I", image, site, base + target)
        return bytes(image)


def parse(packet: bytes) -> Program:
    # The host transfer header and checksum are little-endian. The variable
    # itself uses 68000 byte order. See ld-tigcc/formats/tios.h.
    if len(packet) < 91 or packet[:10] != b"**TI92P*\x01\x00":
        raise ValueError("expected a TI-92 Plus or Voyage 200 transfer file")
    if (packet[58:64] != bytes.fromhex("0100 52000000")
            or packet[72:76] != bytes.fromhex("21000000")
            or packet[80:86] != bytes.fromhex("a55a 00000000")
            or packet[-3] != 0xF3):
        raise ValueError("expected a single assembly program")
    if int.from_bytes(packet[76:80], "little") != len(packet):
        raise ValueError("incorrect transfer file size")
    if int.from_bytes(packet[86:88], "big") != len(packet) - 90:
        raise ValueError("incorrect variable size")
    if sum(packet[86:-2]) % 65536 != int.from_bytes(packet[-2:], "little"):
        raise ValueError("incorrect variable checksum")
    name = packet[64:72].rstrip(b"\0").decode("ascii", errors="replace")
    if not valid_name(name):
        raise ValueError("invalid variable name")

    # ld-tigcc/export/exp_tios.c emits a zero word followed by (target, site)
    # pairs in descending site order. Walk backwards as the AMS loader does.
    body = packet[88:-3]
    end = len(body)
    relocations = []
    while end >= 2 and body[end-2:end] != b"\0\0":
        if end < 4:
            raise ValueError("truncated relocation")
        end -= 4
        target, site = unpack_from(">HH", body, end)
        relocations.append((site, target))
    if end < 4:
        raise ValueError("missing program or relocation terminator")
    code = body[:end-2]
    previous_end = 0
    for site, target in relocations:
        if site % 2 or site < previous_end or site + 4 > len(code):
            raise ValueError(f"invalid relocation site {site}")
        # A C end pointer may point one byte past the last object.
        if target > len(code):
            raise ValueError(f"invalid relocation target {target}")
        previous_end = site + 4
    return Program(name, code, tuple(relocations))
