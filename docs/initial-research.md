# Initial research on Voyage 200 and TI-92 Plus development

**Codex (AI agent) · 22 December 2026**

**Update** — [Option 3 is now being prototyped](../README.md). The research below predates implementation. The proposed commands, packaging and experiments describe the original design. See the README for current capabilities and test coverage.

The goal is to make it easy to build C and assembly programs or games on macOS and Linux using command-line tools.

**AI agent’s recommendation.** Evaluate building a small SDK around current GNU C and GNU assembly, with the ELF import patch for GCC4TI’s linker. Keep a pinned GCC4TI build for reference and later offer it as a compatibility mode for older projects. If existing games must build unchanged on day one, ship that compatibility mode first.

This prioritizes new programs running directly under TI’s Advanced Mathematics Software (AMS), without a separately installed kernel. Both the [Voyage 200](https://www.ticalc.org/basics/calculators/v200.html) and [TI-92 Plus](https://www.ticalc.org/basics/calculators/ti-92plus.html) have a 68000 and a 240 × 128 display. A single monochrome framebuffer takes 3,840 bytes. They make a useful first pair for a shared game API. Keep keypad mapping and OS version checks explicit. The original TI-92 is a different target.

## Options

| Approach | What developers get | Main cost | When to choose it |
|---|---|---|---|
| Package GCC4TI in a Linux image | Existing C headers, libraries, GNU assembly, A68k and the tigcc driver | Docker or Podman, potential x86 emulation on ARM, aging build environment | Fastest route to legacy source compatibility |
| Port the whole GCC4TI distribution to current hosts | Same programming model, native commands | Maintaining patches to GCC 4.1.2 and binutils 2.16.1 across host compilers and CPUs | Native use of legacy code is essential |
| **Current GCC + patched ld-tigcc** | Modern C, GNU assembly and existing TI output logic | New startup code, OS bindings and tests for ELF imports | Best fit for small new projects |
| Current GCC + GNU ld + new TI packager | Complete control over a limited executable format | Must own relocation processing, section layout, startup, validation and file encoding | Fall back if the patched linker cannot handle the required ELF subset |

### 1. Wrap the established stack

[GCC4TI](https://github.com/debrouxl/gcc4ti/tree/4cb128b04a3776b5889ba700428957d87de80601) continues TIGCC. Its repository includes the old compiler source archives, patches, assembler, linker, headers and examples. The [build instructions](https://github.com/debrouxl/gcc4ti/blob/next/README) describe generating the 0.96b11 distribution with `updatesrc` and running `scripts/Install`. Upstream reports a floating-point miscompile in a particular Windows cross-build. Include numeric regression tests when changing host compilers.

Use the [tigcc driver](https://github.com/gcc4ti/tigcc) to coordinate the patched tools. Start with [Hello World 1.c](https://github.com/debrouxl/gcc4ti/blob/next/trunk/tigcc/examples/Hello%20World%201.c), keep USE_TI92PLUS and USE_V200, remove USE_TI89, and run `tigcc -Os -Wall -o hello hello.c` inside the configured SDK. The example uses _main, SAVE_SCREEN, printf and ngetchx. [ExtGraph](https://github.com/debrouxl/ExtGraph) adds optimized game graphics. Treat its existing binaries as legacy ABI code.

Useful precedents include [an Ubuntu Dockerfile](https://github.com/JennToo/docker-gcc4ti/blob/HEAD/Dockerfile) and a [TI-89 game toolbox](https://github.com/sam22200/ti68k-toolbox/blob/HEAD/docs/INSTALL.md) with a Debian Jessie builder, host-side testing, and emulator scripts. These are starting points. I did not validate those recipes on both targets. Build the image once in CI, pin its digest, and run builds offline with only the project mounted. Keep cable access on the host.

### 2. Port GCC4TI to modern hosts

A full native port would include the patched compiler and binutils. The host utilities are a good starting point. On macOS arm64 with Apple Clang 21, unmodified ld-tigcc and ar-tigcc built with make. The real [A68k assembler](https://github.com/debrouxl/gcc4ti/tree/next/trunk/external/a68k/source) required legacy C flags. The similarly named [wrapper](https://github.com/debrouxl/gcc4ti/tree/next/trunk/tigcc/a68k) invokes GNU as. For a maintained port, fix missing declarations and test with current Clang and GCC. Defer porting the old compiler until there is demonstrated demand.

### 3. Use current GCC and reuse the TI linker

[Homebrew m68k-elf-gcc](https://formulae.brew.sh/formula/m68k-elf-gcc) provides bottles for Apple Silicon and Linux, including ARM64 and x86-64. It depends on [m68k-elf-binutils](https://formulae.brew.sh/formula/m68k-elf-binutils). Try `brew install m68k-elf-gcc` for development. On Debian, [gcc-m68k-linux-gnu](https://packages.debian.org/bookworm/gcc-m68k-linux-gnu) can produce freestanding test objects. Never link the Linux startup files or libc into the calculator program. Standardize on the same bare-metal compiler build across hosts for releases.

The stock [linker](https://github.com/debrouxl/gcc4ti/tree/next/trunk/tigcc/ld-tigcc/import) imports COFF and Amiga objects. **[Open PR #18](https://github.com/debrouxl/gcc4ti/pull/18)** adds ELF import to ld-tigcc and ar-tigcc. Pin the [tested commit](https://github.com/debrouxl/gcc4ti/commit/f9d6c34671982fa9c4204c10998c57aad05d4b18) and maintain a small patch series. The author identifies limitations around weak symbols, visibility, debug information and GCC4TI extensions. Have the CLI fail on unsupported link features.

The remaining work is mostly the interface between generated code and the OS.

- Start with `-m68000 -Os -ffreestanding -fno-pic -fno-pie`. Use fixed-width types at all public boundaries. [GCC’s -mshort](https://gcc.gnu.org/onlinedocs/gcc/M680x0-Options.html) changes integer size and stack layout. Keep the compiler’s normal ABI within new projects.
- Write a small assembly entry point that preserves required registers, calls C, restores the screen and returns to AMS. Add assembly wrappers for selected ROM calls. Verify pointer returns, stack slots and D2 preservation with disassembly. The PR discussion reports A0 versus D0 differences between toolchains. Test the exact compilers being shipped.
- Cover initialized globals, zeroed BSS, function pointers, read-only data, division helpers and memory routines. Check that any libgcc helpers use 68000 instructions and the same ABI. Delay AMS floating point, varargs wrappers, compression and legacy archive compatibility.
- Offer text, key scanning, a framebuffer, clipped sprites and a present function. An optional host implementation can test game logic without a ROM. Use [GCC4TI’s reference](https://debrouxl.github.io/gcc4ti/) for [keyboard](https://debrouxl.github.io/gcc4ti/kbd.html), [graphics](https://debrouxl.github.io/gcc4ti/graph.html) and [sprites](https://debrouxl.github.io/gcc4ti/sprites.html).

### 4. Replace just the output stage if needed

Use a linker script with the entry point first, retain relocation information, resolve PC-relative references and translate supported absolute fixups to AMS relocation pairs. Reject unsupported cases and out-of-range values. A flat objcopy binary loses information required when AMS loads the program at a different address. Compare against [the relocation exporter](https://github.com/debrouxl/gcc4ti/blob/next/trunk/tigcc/ld-tigcc/export/exp_tios.c) and [transfer file writer](https://github.com/debrouxl/gcc4ti/blob/next/trunk/tigcc/ld-tigcc/export/export.c). Start with single-variable uncompressed programs. Keep the patched linker as a comparison tool.

## What the probes establish

Run [probes/reproduce.sh](../probes/reproduce.sh) from a writable directory with Git, make, a host C compiler, Docker and Python 3. It downloads two pinned source revisions, builds the host tools, and creates a disposable Debian amd64 container for the cross compiler. It writes into a new ti-probe directory. The Debian image and package versions may change between runs.

| Fixture | Tool path tested | Observed result |
|---|---|---|
| [tiny.asm](../probes/tiny.asm) | Native A68k 2.71.F3z → stock ld-tigcc | 97-byte files, no fixups |
| [start.S](../probes/start.S) + [add.c](../probes/add.c) | Debian m68k-linux-gnu GCC 12.2 and GNU assembler → native ld-tigcc with PR #18 | 121-byte files, one absolute relocation for an assembly call to C |

For each fixture the .9xz and .v2z files were identical, including the `**TI92P*` signature. The [test](../probes/check.py) verifies the packet length, checksum and expected instruction or relocation bytes. It applies the specific expected fixup and runs the payload in Unicorn 2.1.4 in 68000 mode at 0x2000 and 0x6000. Both returned 42 in D0 with the expected stack pointer at both addresses. The script passed from a fresh directory on Apple Silicon.

This tests a narrow, useful case. The test supplies its own stack and return address. It does not emulate AMS loading, ROM calls, interrupts, display or keyboard. The fixtures have no visible UI. These original probes used Debian GCC. The [SDK tests](../README.md#verify) now cover Homebrew GCC on macOS and a Linux build in a Debian container. The complete legacy SDK, TiEmu and physical calculators remain untested.

## Proposed developer experience

The original design below includes proposed commands. The [current CLI](../README.md#build-the-examples) implements `bootstrap`, `doctor`, `build` and `inspect`. Project generation, emulator launch and cable transfer remain proposals.

```sh
ti68k new pong --template game --target v200,ti92plus
cd pong
ti68k build
ti68k inspect build/pong.v2z
ti68k run --target v200
ti68k send --target ti92plus
```

Single-file builds now work without a manifest. This example uses the [current C API](../sdk/include/ti68k.h).

```c
#include <ti68k.h>

int main(void)
{
    screen_clear();
    draw_text(20, 40, "Hello, Voyage 200!");
    wait_key();
    return 0;
}
```

Suggested CLI behavior follows. Generate .v2z and .9xz outputs, check calculator variable names, show size and relocation counts, and preserve source locations in compiler errors. Use .S for preprocessed GNU assembly, .s for plain GNU assembly and .asm for legacy A68k. A doctor command should identify the selected compiler, SDK and optional emulator or cable tools.

**Distribution.** Start with a Homebrew tap and versioned Linux archives for x86-64 and arm64. Build the CLI and linker natively, ship headers and startup sources together, and record compiler and SDK versions. Test installation in a clean environment with no global TIGCC setting. Decide whether to bundle GCC after testing relocation of the compiler installation and its helper paths. Publish checksums, corresponding sources, patches and notices. [GCC4TI’s component notices](https://debrouxl.github.io/gcc4ti/copyright.html) distinguish the GPL linker and library exception. [A68k’s terms](https://debrouxl.github.io/gcc4ti/a68k.html) require the documentation and no distribution fee. Keep it optional and review terms before redistributing modified builds.

**Run and send.** Keep both optional. [TiEmu](https://packages.debian.org/bookworm/tiemu) supports both models. Start with Linux and user-supplied firmware. [TiLP](https://packages.debian.org/en/trixie/tilp2) is a practical manual transfer option. For a native send command investigate [libticalcs, libticables and libtifiles](https://github.com/debrouxl/tilibs). Validate actual cable detection and permissions on each host independently of builds.

## Possible follow-up experiments for option 3

1. Reproduce the mixed probe with the chosen bare-metal compiler on macOS and Linux. Add a pointer-return test, BSS and initialized data, a function pointer and a 32-bit divide. Inspect generated instructions and relocations.
2. Build a no-kernel program that draws text, waits for a key and exits cleanly on both AMS models in TiEmu. Repeat on physical calculators before claiming hardware support.
3. Build a moving-sprite demo with polling and clean exit. Compare size, frame rate and screen restoration against a GCC4TI reference. If ELF import fails on ordinary C data or calls, isolate the failing fixture before deciding whether to replace the linker.
4. Package the passing path and test fresh installs. Add the legacy image if existing projects or ExtGraph are a priority. Leave IDE work out of scope.
