#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?output directory required}"
mkdir -p "$out"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 \
  -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fstack-usage \
  -c firmware/arm_probe/first_update.c -o "$out/first_update.o"
# Require an ELF relocatable object; never link or convert to .bin/.upg.
readelf -h "$out/first_update.o" | grep -E 'Type: +REL'
readelf -h "$out/first_update.o" | grep -E 'Machine: +ARM'
{
  echo "NOT FLASHABLE. No linker placement, reset vector, hardware HAL or loader integration."
  echo "Source commit: $(git rev-parse HEAD)"
  echo "Target: Cortex-M4 candidate; actual Raise silicon not verified"
  clang --version
  sha256sum "$out/first_update.o"
  size "$out/first_update.o"
  readelf -h -SW -s -r "$out/first_update.o"
  echo "Static individual function frames (not maximum nested/IRQ stack):"
  cat "$out/first_update.su"
} > "$out/BUILD_REPORT.txt"
cp docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md "$out/README.md"
