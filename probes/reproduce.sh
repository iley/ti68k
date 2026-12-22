#!/bin/sh
# Run in a fresh scratch directory. Needs git, make, a C compiler, Docker and Python 3.
set -eu
src=$(cd "$(dirname "$0")" && pwd)
mkdir ti-probe
cd ti-probe
cp "$src"/tiny.asm "$src"/start.S "$src"/add.c "$src"/check.py .
git init -q sdk
git -C sdk remote add origin https://github.com/debrouxl/gcc4ti.git
git -C sdk fetch --depth=1 origin 4cb128b04a3776b5889ba700428957d87de80601 f9d6c34671982fa9c4204c10998c57aad05d4b18
git -C sdk checkout -q 4cb128b04a3776b5889ba700428957d87de80601
git -C sdk worktree add -q ../elf f9d6c34671982fa9c4204c10998c57aad05d4b18
make -C sdk/trunk/external/a68k/source CFLAGS='-Os -std=gnu89 -fcommon -Wno-error=implicit-function-declaration'
make -C sdk/trunk/tigcc/ld-tigcc
make -C elf/trunk/tigcc/ld-tigcc
sdk/trunk/external/a68k/source/A68k -g -t tiny.asm -otiny.o
sdk/trunk/tigcc/ld-tigcc/ld-tigcc -v -o tiny tiny.o
mkdir inputs
cp start.S add.c inputs/
docker run --rm --platform linux/amd64 -v "$PWD/inputs:/work" -w /work debian:bookworm-slim sh -ec '
apt-get update
apt-get install -y --no-install-recommends gcc-m68k-linux-gnu
m68k-linux-gnu-gcc -m68000 -Os -ffreestanding -fno-pic -fno-pie -fno-asynchronous-unwind-tables -c start.S add.c
m68k-linux-gnu-objdump -dr start.o add.o
'
cp inputs/*.o .
elf/trunk/tigcc/ld-tigcc/ld-tigcc -v -o mixed start.o add.o
python3 -m venv venv
venv/bin/python -m pip install unicorn==2.1.4
venv/bin/python check.py
