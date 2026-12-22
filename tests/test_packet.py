import unittest

from ti_packet import parse, valid_name


# Header for a single main\mixed variable, followed by a configurable body.
def packet(body_hex):
    body = bytes.fromhex(body_hex) + b"\xf3"
    header = (b"**TI92P*\x01\x00main" + bytes(44) + bytes.fromhex("0100 52000000")
              + b"mixed\0\0\0\x21\0\0\0" + (90 + len(body)).to_bytes(4, "little")
              + bytes.fromhex("a55a 00000000"))
    data = len(body).to_bytes(2, "big") + body
    return header + data + (sum(data) % 65536).to_bytes(2, "little")


class PacketTests(unittest.TestCase):
    def test_no_relocations(self):
        image = parse(packet("702a 4e75 0000"))
        self.assertEqual(image.name, "mixed")
        self.assertEqual(image.relocations, ())
        self.assertEqual(image.relocate(0x6000), bytes.fromhex("702a 4e75"))

    def test_relocations(self):
        image = parse(packet("4e75 00000000 00000000 0000 000a 0006 0000 0002"))
        self.assertEqual(image.relocations, ((2, 0), (6, 10)))
        for base in (0x2000, 0x6000):
            expected = b"\x4e\x75" + base.to_bytes(4, "big") + (base + 10).to_bytes(4, "big")
            self.assertEqual(image.relocate(base), expected)
        self.assertEqual(image.code, b"\x4e\x75" + bytes(8))

    def test_names(self):
        self.assertTrue(valid_name("Abc_1234"))
        for name in ("", "123", "abcdefghi", "naïve", "a.b", "a\0b"):
            with self.subTest(name=name):
                self.assertFalse(valid_name(name))

    def test_corruption(self):
        data = packet("702a 4e75 0000")
        for index in (0, 58, 60, 64, 72, 76, 80, 86, 88, -3, -1):
            with self.subTest(index=index), self.assertRaises(ValueError):
                bad = bytearray(data)
                bad[index] ^= 0xFF
                parse(bytes(bad))
        for size in range(len(data)):
            with self.subTest(size=size), self.assertRaises(ValueError):
                parse(data[:size])

    def test_invalid_relocations_with_valid_checksum(self):
        for body in (
            "0000",  # No code.
            "702a 4e75",  # No terminator.
            "4e75 00000000 0000 0000 0004",  # Site extends into table.
            "4e75 00000000 0000 0007 0002",  # Target past end pointer.
            "4e75 00000000 0000 0000 0001",  # Unaligned site.
            "4e75 00000000 00000000 0000 0000 0004 0000 0002",  # Overlap.
        ):
            with self.subTest(body=body), self.assertRaises(ValueError):
                parse(packet(body))
