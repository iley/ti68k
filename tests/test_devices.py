"""Exercise the calculator input and clock with synthetic MMIO and AMS."""
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

from unicorn import Uc, UC_ARCH_M68K, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_MODE_BIG_ENDIAN
from unicorn import m68k_const as reg
from ti_packet import parse

ROOT = Path(__file__).resolve().parents[1]
TABLE = 0x1000
TICK = 0x800
ROWS = 0x600018
STATUS = 0x9000
FLUSH = STATUS + 2


class DeviceTests(unittest.TestCase):
    def execute(self, packet, scans, count=0x500, frames=None):
        cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        cpu.ctl_set_cpu_model(reg.UC_CPU_M68K_M68000)
        cpu.mem_map(0, 0x20000)
        cpu.mem_map(0x600000, 0x1000)
        cpu.mem_write(ROWS, b"\x03\x66")
        cpu.mem_write(0xc8, struct.pack(">I", TABLE))
        cpu.mem_write(TABLE - 4, struct.pack(">I", count))
        if count > 0x4fc:
            cpu.mem_write(TABLE + 4 * 0x4fc, struct.pack(">I", TICK))
            cpu.mem_write(TICK, struct.pack(">I", 0xfedcba98))
        for index, address in ((0x29c, STATUS), (0x180, FLUSH)):
            cpu.mem_write(TABLE + 4 * index, struct.pack(">I", address))
            cpu.mem_write(address, bytes.fromhex("4e75"))

        lcd = bytes(range(256)) * 15
        cpu.mem_write(0x4c00, lcd)
        masks = []
        flushes = []
        rows = []

        def rom_call(cpu, pc, size, data):
            cpu.reg_write(reg.UC_M68K_REG_D2, 0xdead)
            if pc == FLUSH:
                flushes.append(len(masks))
                return
            sp = cpu.reg_read(reg.UC_M68K_REG_A7)
            mask, = struct.unpack(">H", cpu.mem_read(sp + 4, 2))
            if len(masks) % 2:
                self.assertEqual(cpu.mem_read(ROWS, 2), b"\x03\x66")
                self.assertEqual(rows, [0, 4, 6, 8, 9])
                rows.clear()
            elif frames is not None:
                frames.append(bytes(cpu.mem_read(0x4c00, len(lcd))))
            cpu.reg_write(reg.UC_M68K_REG_D0, masks[-1] if masks else 0x0200)
            masks.append(mask)

        def columns(cpu, access, addr, size, value, data):
            self.assertEqual(masks[-1], 0x0700)
            mask, = struct.unpack(">H", cpu.mem_read(ROWS, 2))
            row = (mask ^ 0xffff).bit_length() - 1
            self.assertEqual(mask, 0xffff ^ (1 << row))
            rows.append(row)
            active = scans[len(masks) // 2].get(row, 0)
            cpu.mem_write(addr, bytes([active ^ 0xff]))

        def clock(cpu, access, addr, size, value, data):
            tick, = struct.unpack(">I", cpu.mem_read(TICK, 4))
            cpu.mem_write(TICK, struct.pack(">I", tick + 1))

        if frames is not None:
            cpu.hook_add(UC_HOOK_MEM_READ, clock, begin=TICK, end=TICK + 3)
        cpu.hook_add(UC_HOOK_CODE, rom_call, begin=STATUS, end=FLUSH)
        cpu.hook_add(UC_HOOK_MEM_READ, columns, begin=ROWS + 3, end=ROWS + 3)
        base = 0x10000
        cpu.mem_write(base, packet.relocate(base))
        cpu.mem_write(0xf000, struct.pack(">I", 0xa000))
        cpu.reg_write(reg.UC_M68K_REG_SR, 0)
        cpu.reg_write(reg.UC_M68K_REG_A7, 0xf000)
        cpu.emu_start(base, 0xa000, count=10000000)
        self.assertEqual(cpu.reg_read(reg.UC_M68K_REG_PC), 0xa000)
        self.assertEqual(cpu.mem_read(0x4c00, len(lcd)), lcd)
        self.assertEqual(masks, [0x0700, 0x0200] * len(scans))
        self.assertEqual(flushes, [len(masks)] if scans else [])
        return cpu.reg_read(reg.UC_M68K_REG_D0)

    def test_device_calls(self):
        with tempfile.TemporaryDirectory() as work:
            source = Path(work) / "probe.c"
            source.write_text("""
#include "play.h"
int main(void) {
    if (!clock_available()) return 1;
    if (ticks() != 0xfedcba98u) return 2;
    if (keys() != (KEY_LEFT | KEY_UP | KEY_DROP | KEY_PAUSE)) return 3;
    if (keys() != (KEY_RIGHT | KEY_DOWN | KEY_START)) return 4;
    if (keys() != (KEY_EXIT | KEY_START)) return 5;
    keys_cleanup();
    return 0;
}
""")
            subprocess.run([ROOT / "ti68k", "build", source], cwd=work, check=True)
            packet = parse((Path(work) / "build/probe.9xz").read_bytes())
        self.assertEqual(self.execute(packet, [], count=0x4fc), 1)
        self.assertEqual(self.execute(packet, [
            {0: 0x30, 4: 1, 6: 0x80},
            {0: 0xc0, 6: 0x40},
            {8: 0x40, 9: 2},
            {8: 0x40}, {},
        ]), 0)

    def test_blocks(self):
        with tempfile.TemporaryDirectory() as work:
            sources = sorted((ROOT / "examples/blocks").glob("*.c"))
            subprocess.run([ROOT / "ti68k", "build", "-n", "blocks", *sources],
                           cwd=work, check=True)
            out = Path(work) / "build"
            data = (out / "blocks.v2z").read_bytes()
            self.assertEqual(data, (out / "blocks.9xz").read_bytes())
            packet = parse(data)
        frames = []
        scans = [{}, {0: 0x10}, {}, {4: 1}, {}]
        # Pause, attempt a drop, resume, then pile up until spawn is blocked.
        scans += [{6: 0x80}, {}, {4: 1}, {}, {6: 0x80}, {}]
        scans += [{4: 1}, {}] * 24
        scans += [{9: 2}, {}, {8: 0x40}, {}]
        self.assertEqual(self.execute(packet, scans, frames=frames), 0)
        # Left wall at x=89, followed by movement and a hard drop.
        self.assertTrue(all(frames[0][y * 30 + 11] & 0x40 for y in range(3, 125)))
        self.assertNotEqual(frames[1], frames[2])
        self.assertNotEqual(frames[3], frames[4])
        # A dropped piece leaves solid pixels on the bottom row inside the wall.
        self.assertFalse(any(frames[0][120 * 30 + 12:120 * 30 + 18]))
        self.assertTrue(any(frames[4][120 * 30 + 12:120 * 30 + 18]))

        self.assertNotEqual(frames[5], frames[6])
        self.assertEqual(frames[6], frames[9])
        self.assertEqual(frames[5], frames[10])
        # Only game over displays the bottom-right retry prompt.
        def retry(frame):
            return any(frame[116 * 30 + 20:116 * 30 + 29])

        self.assertTrue(retry(frames[-4]))
        self.assertFalse(retry(frames[-3]))
        self.assertFalse(any(frames[-3][120 * 30 + 12:120 * 30 + 18]))
