"""Build through the CLI and run relocated programs with mock AMS calls."""
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from unicorn import Uc, UC_ARCH_M68K, UC_HOOK_CODE, UC_MODE_BIG_ENDIAN
from unicorn import m68k_const as reg
from ti_packet import parse

ROOT = Path(__file__).resolve().parents[1]
LCD = bytes(range(256)) * 15
STACK = 0xf000
RETURN = 0x9000


class BuildTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)

    def cli(self, *args, success=True):
        result = subprocess.run([ROOT / "ti68k", *args], cwd=self.work,
                                text=True, capture_output=True)
        self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
        return result

    def execute(self, program, base, expected, expected_calls):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(reg.UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x10000)
        cpu.mem_write(base, program.relocate(base))
        cpu.mem_write(0x4c00, LCD)
        cpu.mem_write(STACK, struct.pack(">I", RETURN))
        cpu.reg_write(reg.UC_M68K_REG_SR, 0)
        cpu.reg_write(reg.UC_M68K_REG_A7, STACK)
        saved = {}
        for group, stop in (("D", 8), ("A", 7)):
            for i in range(2, stop):
                index = getattr(reg, f"UC_M68K_REG_{group}{i}")
                saved[index] = 0x12340000 + index
                cpu.reg_write(index, saved[index])

        calls = []

        def rom_call(cpu, pc, size, data):
            calls.append(pc)
            cpu.reg_write(reg.UC_M68K_REG_D2, 0xdead)
            if pc == 0x8000:
                cpu.mem_write(0x4c00, bytes(len(LCD)))
            elif pc == 0x8002:
                sp = cpu.reg_read(reg.UC_M68K_REG_A7)
                x, y, ptr, attr = struct.unpack(">hhIH", cpu.mem_read(sp + 4, 10))
                self.assertEqual((x, y, attr), (20, 40, 1))
                self.assertEqual(cpu.mem_read(ptr, 15), b"Hello, TI-68k!\0")
            elif pc == 0x8006:
                # The first poll sees the ball at (0,0), the second at (1,1).
                offset = calls.count(pc) - 1
                frame = bytearray(len(LCD))
                for row, bits in enumerate(bytes.fromhex("3c7ecfdfffff7e3c")):
                    struct.pack_into(">H", frame, (row + offset) * 30, bits << (8 - offset))
                self.assertEqual(cpu.mem_read(0x4c00, len(LCD)), frame)
                cpu.reg_write(reg.UC_M68K_REG_D0, 13 if offset else 0)
            else:
                cpu.reg_write(reg.UC_M68K_REG_D0, 13)

        cpu.mem_write(0xc8, struct.pack(">I", 0x1000))
        for i, index in enumerate((0x19e, 0x1a9, 0x51, 0x52)):
            cpu.mem_write(0x1000 + 4 * index, struct.pack(">I", 0x8000 + 2 * i))
        cpu.mem_write(0x8000, bytes.fromhex("4e75") * 4)
        cpu.hook_add(UC_HOOK_CODE, rom_call, begin=0x8000, end=0x8006)
        # Re-enter the same image to verify that startup resets dirty BSS.
        for _ in range(2):
            calls.clear()
            cpu.reg_write(reg.UC_M68K_REG_A7, STACK)
            cpu.emu_start(base, RETURN, count=300000)
            self.assertEqual(cpu.reg_read(reg.UC_M68K_REG_PC), RETURN)
            self.assertEqual(cpu.reg_read(reg.UC_M68K_REG_A7), STACK + 4)
            self.assertEqual(cpu.reg_read(reg.UC_M68K_REG_D0), expected)
            self.assertEqual(calls, expected_calls)
            self.assertEqual(cpu.mem_read(0x4c00, len(LCD)), LCD)
            for index, value in saved.items():
                self.assertEqual(cpu.reg_read(index), value)

    def test_programs(self):
        for name, sources, expected, calls in (
            ("hello", ["examples/hello.c"], 0, [0x8000, 0x8002, 0x8004]),
            ("bounce", ["examples/bounce.c"], 0, [0x8006, 0x8006, 0x8004]),
            ("mixed", ["tests/mixed.c", "tests/add.S"], 42, []),
        ):
            with self.subTest(name=name):
                self.cli("build", *(ROOT / path for path in sources))
                path = self.work / "build" / (name + ".v2z")
                self.assertEqual(path.read_bytes(), path.with_suffix(".9xz").read_bytes())
                program = parse(path.read_bytes())
                self.assertEqual(program.name, name)
                self.assertIn(f"{len(program.relocations)} relocations",
                              self.cli("inspect", path).stdout)
                for base in (0x2000, 0x6000):
                    self.execute(program, base, expected, calls)

    def test_reject_unsupported(self):
        src = self.work / "bad.c"
        self.cli("build", src, "-n", "9bad", success=False)
        for definition, message in (
            ("__attribute__((weak)) int main(void) { return 1; }", "unsupported"),
            ("extern int missing(void); int main(void) {return missing();}", "missing"),
            ("__attribute__((constructor)) void init(void) {extern void f(void); f();}", "unsupported"),
        ):
            src.write_text(definition)
            self.assertIn(message, self.cli("build", src, success=False).stderr)
            self.assertFalse(list((self.work / "build").iterdir()))
