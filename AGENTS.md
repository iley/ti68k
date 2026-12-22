# Working on ti68k

At the end of each task, commit your changes before reporting completion.
Leave unrelated changes out of the commit.

Keep [README.md](README.md) focused on installation and use. Record development
constraints and validation status here. The [initial research](docs/initial-research.md)
explains the toolchain choice. The [probes](probes/) are independent of the SDK.

## Validation status

Calculator tests use Unicorn in 68000 mode with simulated ROM calls and ports.
Neither model has been validated in TiEmu, on real AMS or on hardware. The
mocks cannot establish loader behavior, interrupt timing, clock rate, keyboard
settling or LCD behavior. Follow the [device checks](docs/devices.md) with
`examples/keytest.c` before testing Cairn. Track outstanding checks in the
[game checklist](docs/game-milestone.md#proposed-completion-checklist).

The 16-test suite and SDL2 dummy-driver smoke tests passed on Apple Silicon
macOS and Debian Bookworm amd64. The extended Unicorn restart scenario was
verified on macOS. Cairn produced 107 relocations and identical bytes for both
models within each build. These sizes include static storage in the payload
and transfer metadata in the packet.

| Compiler | Packet | Payload |
| --- | ---: | ---: |
| m68k-elf-gcc 16.2.0 | 9,355 B | 8,834 B |
| m68k-linux-gnu-gcc 12 | 9,357 B | 8,836 B |

## Build and test

Follow the README for prerequisites. Set `CROSS_COMPILE=m68k-linux-gnu-`
with `export` in each Debian shell. The default is `m68k-elf-`. Bootstrap
builds the [pinned ld-tigcc](https://github.com/debrouxl/gcc4ti/commit/f9d6c34671982fa9c4204c10998c57aad05d4b18)
under `.tools/`. Subsequent builds work offline. SDL2 is optional for desktop
previews and unnecessary for the test suite.

```sh
./ti68k bootstrap
./ti68k doctor
python3 -m venv .tools/venv
.tools/venv/bin/python -m pip install unicorn==2.1.4
.tools/venv/bin/python -m unittest discover -s tests -v
```

The build tests relocate hello, bounce and the mixed C/assembly fixture at
0x2000 and 0x6000 and run each twice. Preserve checks for ROM arguments,
screen and register restoration, BSS reset, pointer returns and arithmetic.
Host tests cover drawing, packet corruption and game logic. Device tests
exercise the linked game through a round, restart and exit.

## Toolchain and runtime conventions

- Compile the runtime and application with the same compiler. Use its normal
  68000 ABI with 32-bit int and pointer arguments. Pointer return registers
  can differ across toolchains. Adapt AMS word arguments and preserve D2
  around ROM calls. See [the mixed fixture](tests/mixed.c) and [add.S](tests/add.S).
- Use ordinary text, data, read-only data and BSS with at most word alignment.
  The ELF importer accepts absolute 32-bit and PC-relative 16-bit relocations
  from trusted sources. Keep weak symbols, non-default visibility, constructors
  and linker diagnostics fatal.
- Both extensions use the TI-92 Plus packet format. Check byte equality,
  name, size, checksum and relocation table before publishing either file.
- [Startup](sdk/start.S) saves D2–D7 and A2–A6, clears BSS, backs up the LCD,
  calls main and restores the screen and registers on normal return. Reserve
  3,840 stack bytes for the LCD alone. BSS consumes packet space. Writable
  initialized globals can retain changes across launches in RAM.
- The freestanding runtime provides 32-bit multiply, divide and remainder and
  the four [memory functions](sdk/include/string.h). Avoid dependencies on
  libc, libgcc, floating point, legacy TIGCC libraries or A68k input.

## Graphics and input

- Keep the 3,840-byte packed 240 × 128 `Frame` in static storage. Compose
  sprites and [drawing operations](sdk/include/draw.h) before calling
  `present()`. AMS text and screen clearing write directly to the LCD.
- [play.h](sdk/include/play.h) provides key masks, edge and repeat tracking,
  a seedable generator and unsigned tick differences. Check `clock_available()`
  before `ticks()`, convert with `TICKS_PER_SECOND` and call `keys_cleanup()`
  before returning. Cleanup waits for all mapped keys to be released and
  flushes the AMS queue. Keep programs in RAM because this can process events.
- [Cairn’s loop](examples/blocks/loop.c) runs 50 simulation steps per second
  from a nominal 20 Hz calculator clock or a millisecond desktop clock. Use
  one key snapshot per batch, redraw once when visible state changes, cap
  catch-up at one second and discard elapsed time while paused.
