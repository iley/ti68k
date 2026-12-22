# ti68k

ti68k is an experimental SDK for writing TI-92 Plus and Voyage 200 programs
in C and GNU assembly. Programs run directly under TI’s Advanced Mathematics
Software (AMS) without a separate kernel.

Run the commands below from the repository root with Python 3.9 or later.

## Build your first calculator program

Install Git, make, a C compiler and the m68k GCC toolchain.

**macOS** with Command Line Tools and Homebrew

```sh
brew install m68k-elf-gcc
```

**Debian**

```sh
sudo apt install build-essential ca-certificates git python3 python3-venv gcc-m68k-linux-gnu
export CROSS_COMPILE=m68k-linux-gnu-
```

On Debian, repeat the `export` in each new shell.

On either system, run `bootstrap` once to download and build the linker.
Then check the toolchain and build [hello.c](examples/hello.c).

```sh
./ti68k bootstrap
./ti68k doctor
./ti68k build examples/hello.c
```

The build produces `build/hello.9xz` for the TI-92 Plus and `build/hello.v2z`
for the Voyage 200. The program displays a greeting and waits for a keypress.

**Keep programs unarchived in RAM.** AMS can delete archived copies while
processing events. Calculator builds have only been tested in CPU emulation
with simulated AMS calls and hardware.

## Write your own program

Copy [hello.c](examples/hello.c) to `myprog.c`, edit `int main(void)` and
use [ti68k.h](sdk/include/ti68k.h) as the API reference.

```sh
./ti68k build myprog.c
./ti68k inspect build/myprog.v2z
```

Pass multiple `.c`, `.S` (preprocessed assembly) or `.s` files to build them
together. The first filename supplies the program name. Use `-n myprog` to
choose a name or `-o dist` to change the output directory. Names are lowercased
and can contain up to eight ASCII letters, digits or underscores, starting
with a letter.

See [bounce.c](examples/bounce.c) for sprite animation. For keyboard and
clock input, try [keytest.c](examples/keytest.c) on AMS 2.00+ and follow
the [device checks](docs/devices.md).

## Play Cairn on your desktop

[Cairn](examples/blocks/) is a falling-block game. For a desktop preview,
you only need Python, a C compiler and SDL2 development files. Install SDL2
with `brew install sdl2-compat` on macOS or `sudo apt install libsdl2-dev`
on Debian, then run

```sh
./ti68k run --host examples/blocks/*.c
```

Use Left and Right to move, Up to rotate, Down to lower and Space to drop.
Press P to pause or resume, Enter to restart after game over and Esc to exit.

Desktop previews support C programs that draw into a frame and call
`present()`. Direct AMS calls such as those in `hello.c` require a calculator
build. To build Cairn for AMS 2.00+, use the calculator toolchain above.

```sh
./ti68k build -n blocks examples/blocks/*.c
```
