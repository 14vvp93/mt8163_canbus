#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?output directory required}"
mkdir -p "$out"
for name in first_update v0113_bridge; do
  target="$name"
  if [[ "$name" == v0113_bridge ]]; then target=v0113_observer; fi
  clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 \
    -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fstack-usage \
    -c "firmware/arm_probe/$name.c" -o "$out/$target.o"
done
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb \
  -c firmware/arm_probe/v0113_bridge.S -o "$out/v0113_bridge.o"
# Only ELF relocatable objects; no linked binaries or installation images.
for object in "$out/first_update.o" "$out/v0113_observer.o" "$out/v0113_bridge.o"; do
  readelf -h "$object" | grep -E 'Type: +REL'
  readelf -h "$object" | grep -E 'Machine: +ARM'
done
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_CALL .*n12_v0113_observe_record'
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_JUMP24 .*n12_v0113_stock_dispatch'
readelf -sW "$out/v0113_observer.o" | grep -E 'UND +n12_v0113_context$'
{
  echo "NOT FLASHABLE. No linker placement, reset vector, hardware HAL or loader integration."
  echo "Source commit: $(git rev-parse HEAD)"
  echo "Target: Cortex-M4, V0113 application baseline."
  clang --version
  sha256sum "$out/first_update.o" "$out/v0113_observer.o" "$out/v0113_bridge.o"
  size "$out/first_update.o" "$out/v0113_observer.o" "$out/v0113_bridge.o"
  readelf -h -SW -s -r "$out/first_update.o" "$out/v0113_observer.o" "$out/v0113_bridge.o"
  echo "Static individual frames (not maximum nested/IRQ stack); assembly bridge saves 24 bytes:"
  cat "$out/first_update.su" "$out/v0113_observer.su"
} > "$out/BUILD_REPORT.txt"
cp docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md "$out/README.md"
cp docs/research/recovery/N12_V0113_DEVELOPMENT.md "$out/V0113_INTEGRATION.md"
