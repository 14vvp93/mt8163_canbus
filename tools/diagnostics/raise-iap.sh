#!/system/bin/sh
# Run as root, with AutoCan and AutoCanUpgrade stopped.
set -eu
PORT=/dev/ttyS2
MODE=${1:-listen}
case "$MODE" in listen|iap) ;; *) echo "Usage: sh raise-iap.sh listen|iap"; exit 2;; esac
[ "$(id -u)" = 0 ] || { echo "Root required"; exit 1; }
# Refuse concurrent users of the port.
echo "Checking UART ownership..."
busy=$(ls -l /proc/[0-9]*/fd/* 2>/dev/null | grep ' -> /dev/ttyS2$' || true)
[ -z "$busy" ] || { echo "$busy"; echo "UART busy"; exit 1; }
echo "UART ownership scan complete"
command -v stty >/dev/null
command -v timeout >/dev/null
command -v od >/dev/null
OLD=$(stty -F "$PORT" -g)
trap 'stty -F "$PORT" "$OLD" || true' EXIT
stty -F "$PORT" 19200 raw -echo cs8 -parenb -cstopb -istrip -crtscts -ixon -ixoff
echo "Listening at 19200 for 8 seconds"
timeout 8 cat "$PORT" | od -An -tx1 -v
[ "$MODE" = iap ] || exit 0
echo "Explicit IAP entry: writes stock boot marker; no UPG transfer"
printf 'Type ENTER-IAP to continue: '
read -r answer
[ "$answer" = ENTER-IAP ] || exit 1
printf '\331\106\214\356' > "$PORT"
stty -F "$PORT" 38400 raw -echo cs8 -parenb -cstopb -istrip -crtscts -ixon -ixoff
echo "Listening at 38400; requesting IAP version"
timeout 6 cat "$PORT" | od -An -tx1 -v &
reader=$!
for i in 1 2 3; do
  printf '\056\331\001\006\037' > "$PORT"
  sleep 1
done
wait "$reader" || true
echo "Done; no firmware data sent"
