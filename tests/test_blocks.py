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
