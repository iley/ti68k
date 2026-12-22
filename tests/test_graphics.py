"""Compare clipped sprite output with a pixel-by-pixel reference."""
import ctypes
from pathlib import Path
import subprocess
import tempfile
import unittest


class GraphicsTests(unittest.TestCase):
    def test_sprite(self):
        sdk = Path(__file__).resolve().parents[1] / "sdk"
        with tempfile.TemporaryDirectory() as tmp:
            lib = Path(tmp) / "graphics.so"
            subprocess.run(["cc", "-shared", "-fPIC", "-I", sdk / "include",
                            sdk / "graphics.c", "-o", lib], check=True)
            sprite = ctypes.CDLL(str(lib)).sprite8
            sprite.argtypes = [ctypes.c_void_p, ctypes.c_int16, ctypes.c_int16, ctypes.c_char_p]
            sprite.restype = None
            rows = bytes.fromhex("8142241818244281")
            for x in (-8, -3, 0, 7, 232, 236, 240):
                for y in (-8, -2, 0, 120, 123, 128):
                    # Guard bytes around the frame detect writes past either edge.
                    expected = bytearray([0x55] * (3840 + 512))
                    actual = ctypes.create_string_buffer(bytes(expected))
                    sprite(ctypes.byref(actual, 256), x, y, rows)
                    for j, bits in enumerate(rows):
                        for i, pixel in enumerate(f"{bits:08b}"):
                            if pixel == "1" and 0 <= x+i < 240 and 0 <= y+j < 128:
                                pos = (y+j)*240 + x+i
                                expected[256 + pos//8] |= 128 >> (pos % 8)
                    self.assertEqual(actual.raw[:-1], expected, (x, y))
