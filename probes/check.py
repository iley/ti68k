"""Check these two fixtures only. This is not a general TI file loader."""
from pathlib import Path
from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN
from unicorn.m68k_const import (UC_CPU_M68K_M68000, UC_M68K_REG_A7,
                                UC_M68K_REG_D0, UC_M68K_REG_PC, UC_M68K_REG_SR)


def run(name, base):
    packet = Path(name + ".v2z").read_bytes()
    assert packet == Path(name + ".9xz").read_bytes()
    assert packet[:8] == b"**TI92P*"
    assert int.from_bytes(packet[76:80], "little") == len(packet)
    assert sum(packet[82:-2]) % 65536 == int.from_bytes(packet[-2:], "little")
    assert packet[-3] == 0xF3
    assert int.from_bytes(packet[86:88], "big") == len(packet) - 90
    body = bytearray(packet[88:-3])
    if name == "mixed":
        # One absolute relocation. The JSR operand at 8 points to addone at 16.
        assert body[-6:] == bytes.fromhex("0000 0010 0008")
        assert body[6:12] == bytes.fromhex("4eb9 00000000")
        body[8:12] = (base + 16).to_bytes(4, "big")
        code = body[:-6]
    else:
        assert body == bytes.fromhex("702a 4e75 0000")
        code = body[:-2]
    cpu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    cpu.mem_map(0x1000, 0x10000)
    cpu.mem_write(base, bytes(code))
    cpu.reg_write(UC_M68K_REG_SR, 0)
    cpu.reg_write(UC_M68K_REG_A7, 0xf000)
    cpu.mem_write(0xf000, (0x9000).to_bytes(4, "big"))
    cpu.emu_start(base, 0x9000, count=32)
    assert cpu.reg_read(UC_M68K_REG_PC) == 0x9000
    assert cpu.reg_read(UC_M68K_REG_A7) == 0xf004
    assert cpu.reg_read(UC_M68K_REG_D0) == 42
    print(name, hex(base), "OK")


for fixture in ("tiny", "mixed"):
    for address in (0x2000, 0x6000):
        run(fixture, address)
