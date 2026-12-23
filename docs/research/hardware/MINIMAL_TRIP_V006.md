# Minimal Trip 0.0.6

Owner confirms 0.0.5: all eight labels switch, long PREV enters clock adjustment, long NEXT rounds clock, short NEXT never advances BC. Experiment: send 50C DLC3 0C0100, 010200, 110200 before DIS startup, then repeat 110200 every 620 ms between LCD groups. 620 ms transition spacing is an experimental choice, not measured BK startup timing. Advance only on TXOK; single mailbox owner. No changes to IAP, key mapping or LCD profiles. Stationary test only; BK applicability of BL transitions unknown.
