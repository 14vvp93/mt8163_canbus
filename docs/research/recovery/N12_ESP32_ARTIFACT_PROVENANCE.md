# ESP32 diagnostic artifact provenance

Repository: 14vvp93/mt8163_esp32, main. Pinned source commit 5ac59788f9ea880411ca8377af19611629b096a6. Successful run 50380251634, artifact 17263482044, name raise-swd-diag-esp32s3-v4, archive size 167839 bytes, provider archive digest sha256:01e3ca60e7ec020d62bdb5b39b7c58ea9a76d05e2d8bfe3f7af95c96b331a2a0. Not expired at inspection.

Pinned workflow .github/workflows/swd-diag.yml hardcodes v4 in upload name despite source V10. It runs test_swd.cpp and test_diag.cpp before PlatformIO build and merges an ESP32-S3 4MB image. Expected archive members: raise-swd-diag.bin, README.md, SHA256SUMS.txt. These are workflow-derived expectations, not an independently inspected archive. Archive digest is not the binary digest.

Before using an artifact, verify pinned run, extracted binary checksum and firmware version. This is ESP firmware, not Raise firmware. Do not infer physical validation from CI. No target operations performed. Actual target backup remains outstanding.

CANbus revision-independent backup pair test was integrated in scripts/test.sh at 7b0cdebd05162ab84713dd04f6d9640b41a4174d; run 50456936484 was in progress at inspection.
