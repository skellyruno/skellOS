#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
as --32 src/boot.S -o build/boot.o
g++ -m32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-pie -fno-stack-protector -fno-builtin -Wall -Wextra -Werror -c src/kernel.cpp -o build/kernel.o
ld -m elf_i386 --fatal-warnings -T src/kernel.ld build/boot.o build/kernel.o -o build/skellos.elf
python3 tests/check_elf.py build/skellos.elf
