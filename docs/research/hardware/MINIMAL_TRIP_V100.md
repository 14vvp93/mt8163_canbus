# Minimal Trip V100

Functional V005 successor. Restores original 16000-iteration startup delay and uses stock ADC start, flag-clear and data-read helpers with bounded polling. All eight profiles and button logic unchanged. Bootloader unchanged. Interrupts remain masked deliberately for foreground mailbox ownership; hardware timing and watchdog behavior remain unverified on target. No diagnostic display.
