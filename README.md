# ti68k

An experimental C and GNU assembly SDK for the TI-92 Plus and Voyage 200.
This implements [Option 3](docs/initial-research.md#3-use-current-gcc-and-reuse-the-ti-linker)
with current GCC, the [ELF import revision of ld-tigcc](https://github.com/debrouxl/gcc4ti/commit/f9d6c34671982fa9c4204c10998c57aad05d4b18)
and a small runtime designed to run directly under TI’s Advanced Mathematics
Software (AMS) without a separate kernel.

**Test status** — CPU emulation with simulated AMS calls only. These programs
have not been validated in TiEmu, on real AMS or on hardware. Keep programs
unarchived in RAM for experiments. The startup code doesn't protect archived
copies from deletion during AMS event processing.

## Next milestone

Build a playable Tetris-style falling-block game for the TI-92 Plus and Voyage 200
using the SDK. [The milestone proposal](docs/game-milestone.md), written by
Codex (an AI agent), outlines possible SDK changes, a desktop development
workflow and tests for both targets.

## Build the examples

Use Python 3.9+, Git, make, a host C compiler and m68k GCC with GNU binutils.
On macOS with the Command Line Tools and Homebrew, run
`brew install m68k-elf-gcc`. On Debian you can use the following instead.

```sh
sudo apt install build-essential ca-certificates git python3 python3-venv gcc-m68k-linux-gnu
export CROSS_COMPILE=m68k-linux-gnu-
```

On Debian, set `CROSS_COMPILE` in each shell used for builds or tests.
From the repository root, run

```sh
./ti68k bootstrap
./ti68k doctor
./ti68k build examples/hello.c
./ti68k inspect build/hello.v2z
./ti68k build examples/bounce.c
```

Bootstrap fetches the pinned GCC4TI source into `.tools/` and builds the
linker locally. Subsequent builds work offline. The default compiler prefix is
`m68k-elf-`. The Debian alternative uses the Linux cross compiler for freestanding
objects only. Each build uses the same compiler for the runtime and application.

The CLI writes `.v2z` for Voyage 200 and `.9xz` for TI-92 Plus. Both use the same
TI-92 Plus packet format. The build fails if their contents differ. The CLI checks the name,
size, checksum and relocation table before publishing either file. Use
`-n myprog` to override the first source stem and `-o dist` to change the output
directory. Names are lowercased and must start with an ASCII letter, with up to
seven more letters, digits or underscores.

## Write a program

Start with [hello.c](examples/hello.c) for text and a blocking key read or
[bounce.c](examples/bounce.c) for a moving sprite. The latter polls for any key,
consumes it and exits. It runs as fast as the machine allows.
[ti68k.h](sdk/include/ti68k.h) defines the API. Text and screen clearing use
AMS directly. Sprites draw into a separate 240 × 128 packed frame. Call
`present` to copy it to the LCD. Keep the 3,840-byte frame in static storage.

Define `int main(void)`. Mix C, preprocessed GNU assembly (`.S`) and plain
GNU assembly (`.s`) in one build, for example

```sh
./ti68k build tests/mixed.c tests/add.S
```

* Use the selected compiler's normal 68000 ABI with 32-bit int and pointer
  arguments. Avoid assuming a pointer return register across toolchains.
  The SDK adapts AMS word arguments and saves D2 around ROM calls.
* Startup saves D2–D7 and A2–A6, clears BSS, backs up the LCD on the stack,
  calls main and restores the screen and registers on normal return. Budget
  at least 3,840 stack bytes for the LCD alone. BSS consumes packet space.
  Writable initialized globals can retain changes across launches in RAM.
* The runtime provides 32-bit multiply, divide and remainder plus the four
  memory functions in [string.h](sdk/include/string.h). No libc, libgcc,
  floating-point support, legacy TIGCC libraries or A68k input is included.
* Use ordinary text, data, read-only data and BSS with at most word alignment
  requirements. The CLI allows absolute 32-bit and PC-relative 16-bit ELF
  relocations and rejects weak symbols, non-default visibility, constructors
  and linker diagnostics. This is a limited importer for trusted source files.

## Verify

All nine tests passed on Apple Silicon macOS with Homebrew `m68k-elf-gcc`
16.2.0 and in a Debian Bookworm amd64 container with `m68k-linux-gnu-gcc`
12.2.0. To repeat the checks after bootstrapping the linker, run

```sh
python3 -m venv .tools/venv
.tools/venv/bin/python -m pip install unicorn==2.1.4
.tools/venv/bin/python -m unittest discover -s tests -v
```

The tests build both examples and a mixed-language fixture, relocate each at
0x2000 and 0x6000 and execute each twice in Unicorn's 68000 mode. They check
mock ROM call arguments, two animation frames, screen and register restoration,
BSS reinitialization, pointer returns, indirect calls and arithmetic. Host tests
cover clipping, integer edge cases and corrupt packets. The mocks do not model
AMS loading, interrupts, hardware timing or actual keyboard and display behavior.

The original [feasibility probes](probes/) are independent of this SDK.
