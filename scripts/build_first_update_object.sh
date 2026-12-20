#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?output directory required}"
mkdir -p "$out"
for name in first_update v0113_bridge v0113_state; do
  target="$name"
  if [[ "$name" == v0113_bridge ]]; then target=v0113_observer; fi
  clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 \
    -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fstack-usage \
    -c "firmware/arm_probe/$name.c" -o "$out/$target.o"
done
for name in v0113_bridge v0113_timer_bridge; do
  clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb \
    -c "firmware/arm_probe/$name.S" -o "$out/$name.o"
done
# Partial link only, no fixed addresses or executable file.
objects=("$out/first_update.o" "$out/v0113_observer.o" "$out/v0113_state.o" "$out/v0113_bridge.o" "$out/v0113_timer_bridge.o")
"${N12_LLD:-ld.lld}" -r -o "$out/v0113_package.o" "${objects[@]}"
for object in "${objects[@]}" "$out/v0113_package.o"; do
  readelf -h "$object" | grep -E 'Type: +REL'
  readelf -h "$object" | grep -E 'Machine: +ARM'
done
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_CALL .*n12_v0113_observe_record'
readelf -rW "$out/v0113_bridge.o" | grep -E 'R_ARM_THM_JUMP24 .*n12_v0113_stock_dispatch'
readelf -rW "$out/v0113_timer_bridge.o" | grep -E 'R_ARM_THM_JUMP24 .*n12_v0113_stock_timer_clear'
readelf -sW "$out/v0113_package.o" | grep -E 'UND +n12_v0113_stock_dispatch$'
readelf -sW "$out/v0113_package.o" | grep -E 'UND +n12_v0113_stock_timer_clear$'
if readelf -sW "$out/v0113_package.o" | grep -E 'UND +n12_v0113_(context|ticks)$'; then
  echo "Unresolved context or ticks" >&2
  exit 1
fi
node tools/reverse/audit_v0113_timer.mjs > "$out/V0113_TIMER_MEMORY.json"
node tools/reverse/audit_v0113_foreground.mjs > "$out/V0113_FOREGROUND.json"
{
  echo "NOT FLASHABLE. No placement, reset vector, hardware HAL or loader integration."
  echo "Source commit: $(git rev-parse HEAD)"
  echo "Target: Cortex-M4, V0113 application baseline."
  clang --version
  sha256sum "${objects[@]}" "$out/v0113_package.o"
  size "${objects[@]}" "$out/v0113_package.o"
  readelf -h -SW -s -r "$out/v0113_package.o"
  echo "Static individual frames (not maximum nested/IRQ stack); CAN bridge saves 24 bytes, timer bridge 8:"
  cat "$out/first_update.su" "$out/v0113_observer.su" "$out/v0113_state.su"
} > "$out/BUILD_REPORT.txt"
cp docs/research/recovery/N12_FIRST_UPDATE_OBJECT.md "$out/README.md"
cp docs/research/recovery/N12_V0113_DEVELOPMENT.md "$out/V0113_INTEGRATION.md"
cp docs/research/recovery/N12_V0113_CONTEXT_REPORT.md "$out/V0113_CONTEXT_REPORT.md"
cp docs/research/recovery/N12_V0113_FOREGROUND_REPORT.md "$out/V0113_FOREGROUND_REPORT.md"
