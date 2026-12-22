"""Exercise the calculator game's rules without SDL or a cross compiler."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class BlocksTests(unittest.TestCase):
    def test_rules(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "blocks"
            subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Isdk/include",
                            "-Iexamples/blocks", "tests/test_blocks.c", "sdk/play.c",
                            "examples/blocks/game.c", "-o", binary], cwd=root, check=True)
            subprocess.run([binary], check=True)

    def test_loop(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "loop"
            for flags in ([], ["-DTI68K_HOST"]):
                with self.subTest(flags=flags):
                    subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", *flags,
                                    "-Isdk/include", "-Iexamples/blocks", "tests/test_loop.c",
                                    "sdk/play.c", "examples/blocks/game.c", "examples/blocks/loop.c",
                                    "-o", binary], cwd=root, check=True)
                    subprocess.run([binary], check=True)
