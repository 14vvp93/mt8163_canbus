# Frame parity
CI compares 800 deterministic TX frame vectors, lengths 1..200, four patterns, directly against the original Python frame function. Python script unchanged. This checks framing/checksum, not complete session ordering or physical UART timing. Previous APK #50 and Offline #322 passed.
