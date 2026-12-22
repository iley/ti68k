"""Compare packed drawing operations to a clipped pixel reference."""
import ctypes as ct
from pathlib import Path
import subprocess
import tempfile
import unittest


class DrawTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        sdk = Path(__file__).resolve().parents[1] / "sdk"
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        lib = Path(tmp.name) / "draw.so"
        subprocess.run(["cc", "-shared", "-fPIC", "-I", sdk / "include",
                        sdk / "draw.c", "-o", lib], check=True)
        cls.draw = ct.CDLL(str(lib))
        origin = [ct.c_void_p, ct.c_int16, ct.c_int16]
        for func in (cls.draw.fill_rect, cls.draw.draw_rect):
            func.argtypes = origin + [ct.c_int16, ct.c_int16, ct.c_int]
            func.restype = None
        cls.draw.frame_text.argtypes = origin + [ct.c_char_p]
        cls.draw.frame_number.argtypes = origin + [ct.c_uint32]
        cls.draw.frame_text.restype = cls.draw.frame_number.restype = None

    def check_pixels(self, func, args, pixels, black=True):
        # Include guards on both ends and a nonuniform background.
        expected = bytearray([0x55, 0xaa] * (1920 + 256))
        actual = ct.create_string_buffer(bytes(expected))
        func(ct.byref(actual, 256), *args)
        for x, y in pixels:
            if 0 <= x < 240 and 0 <= y < 128:
                pos = 256 + y * 30 + x // 8
                mask = 128 >> (x % 8)
                if black:
                    expected[pos] |= mask
                else:
                    expected[pos] &= ~mask
        self.assertEqual(actual.raw[:-1], expected, args)

    def test_rectangles(self):
        for outline in (True, False):
            func = self.draw.draw_rect if outline else self.draw.fill_rect
            for x, y, w, h in (
                (-10, -1, 260, 130), (-3, -3, 10, 10), (0, 0, 240, 128),
                (3, 7, 5, 6), (7, 4, 2, 1), (12, 3, 1, 6), (8, 8, 16, 8),
                (239, 127, 32767, 32767), (221, 100, 25, 30), (240, 128, 5, 3),
                (-32768, 0, 32767, 1), (0, 3, 0, 7), (0, 0, 5, -1),
            ):
                pixels = [(i, j) for j in range(max(y, 0), min(y+h, 128))
                          for i in range(max(x, 0), min(x+w, 240))
                          if not outline or i in (x, x+w-1) or j in (y, y+h-1)]
                for black in (0, 1):
                    self.check_pixels(func, (x, y, w, h, black), pixels, black)

    def test_text(self):
        for x in (-7, -4, -1, 0, 3, 6, 234, 239, 240):
            for y in (-2, 60, 124, 128):
                pixels = [(x + dx + i, y + j) for dx in (0, 12)
                          for j, bits in enumerate((14, 17, 17, 31, 17, 17, 17))
                          for i in range(5) if bits & (16 >> i)]
                self.check_pixels(self.draw.frame_text, (x, y, b"A a"), pixels)

    def test_numbers(self):
        for value in (0, 19, 1000, 4294967295):
            actual = ct.create_string_buffer(3840)
            expected = ct.create_string_buffer(3840)
            self.draw.frame_number(actual, 7, 9, value)
            self.draw.frame_text(expected, 7, 9, str(value).encode())
            self.assertTrue(any(actual.raw))
            self.assertEqual(actual.raw, expected.raw)
