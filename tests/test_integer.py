"""Compare the freestanding arithmetic helpers with Python integers."""
import ctypes
from itertools import product
from pathlib import Path
import random
import subprocess
import tempfile
import unittest


def cases():
    edges = [0, 1, 2, 3, 65535, 65536, 65537, 0x7fffffff, 0x80000000,
             0x80000001, 0xfffffffe, 0xffffffff]
    yield from product(edges, repeat=2)
    rng = random.Random(68000)
    for _ in range(2000):
        yield rng.getrandbits(32), rng.getrandbits(rng.randrange(1, 33))


class IntegerTests(unittest.TestCase):
    def test_helpers(self):
        src = Path(__file__).resolve().parents[1] / "sdk" / "integer.c"
        with tempfile.TemporaryDirectory() as tmp:
            lib = Path(tmp) / "integer.so"
            subprocess.run(["cc", "-Os", "-ffreestanding", "-shared", "-fPIC",
                            str(src), "-o", str(lib)], check=True)
            runtime = ctypes.CDLL(str(lib))

            def helper(name, word):
                fn = getattr(runtime, name)
                fn.argtypes = [word, word]
                fn.restype = word
                return fn

            mul = helper("__mulsi3", ctypes.c_uint32)
            udiv = helper("__udivsi3", ctypes.c_uint32)
            umod = helper("__umodsi3", ctypes.c_uint32)
            div = helper("__divsi3", ctypes.c_int32)
            mod = helper("__modsi3", ctypes.c_int32)

            for a, b in cases():
                with self.subTest(a=a, b=b):
                    self.assertEqual(mul(a, b), (a * b) & 0xffffffff)
                    self.assertEqual((udiv(a, b), umod(a, b)),
                                     divmod(a, b) if b else (0, a))

                    x, y = ctypes.c_int32(a).value, ctypes.c_int32(b).value
                    # C truncates toward zero. The helper also wraps INT_MIN/-1.
                    q = abs(x) // abs(y) if y else 0
                    if (x < 0) != (y < 0):
                        q = -q
                    self.assertEqual(div(x, y), ctypes.c_int32(q).value)
                    self.assertEqual(mod(x, y), x - q * y)
