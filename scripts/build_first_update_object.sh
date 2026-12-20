#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?output directory required}"
mkdir -p "$out"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 \
  -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fstack-usage \
  -c firmware/arm_probe/first_update.c -o "$out/first_update.o"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 \
  -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fstack-usage \
  -c firmware/arm_probe/v0113_bridge.c -o "$out/v0113_observer.o"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb \
  -c firmware/arm_probe/v0113_bridge.S -o "$out/v0113_bridge.o"
# Require ELF relocatable objects; never link or convert to .bin/.upg.
for object in "$out/v0113_observer.o" "$out/v0113_bridge.o"; do
  readelf -h "$object" | grep -E 'Type: +REL'
  readelf -h "$object" | grep -E 'Machine: +ARM'
done
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_CALL .*n12_v0113_observe_record'
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_JUMP24 .*n12_v0113_stock_dispatch'
readelf -sW "$out/v0113_observer.o" | grep -E 'UND +n12_v0113_context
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
  cat "$out/first_update.su" "$out/v0113_observer.su"
  echo "V0113 bridge (24 bytes saved register frame; external symbols unresolved):"
  sha256sum "$out/v0113_observer.o" "$out/v0113_bridge.o"
  size "$out/v0113_observer.o" "$out/v0113_bridge.o"
  readelf -h -SW -s -r "$out/v0113_observer.o" "$out/v0113_bridge.o"
} > "$out/BUILD_REPORT.txt"
cp docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md "$out/README.md"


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
cp docs/research/recovery/N12_V0113_DEVELOPMENT.md "$out/V0113_INTEGRATION.md"
