# Raise RZ-MZD05 — Termux update

Owner-approved procedure (2026-12-21). Target: Mazda 3 BK / MT8163 / V0113. This is an experimental bench update, not a qualified deployment.

## Preparation

Download the [Python updater](../../../tools/diagnostics/raise-update.py) and save it as `update.py`. Download and extract the matching [bench candidate #107](https://github.com/14vvp93/mt8163_canbus/actions/runs/50860331418/artifacts/17461754123). Keep the original UPG and checksum manifest together. Use the root of shared Android storage, not the Linux filesystem root:

```text
/sdcard/canbus/
  update.py
  V0113-BK-BENCH.upg
  V0113-BK-BENCH.sha256
```

Termux Python and working root access are prerequisites. Verify recovery readiness and stable power before writing. The UART must be free; if the updater reports UART busy, resolve the existing owner before retrying. Do not blindly kill processes or retry an interrupted write.

## Single command

```sh
su -c '/data/data/com.termux/files/usr/bin/python /sdcard/canbus/update.py --write --upg /sdcard/canbus/V0113-BK-BENCH.upg'
```

When prompted, enter `FLASH` (uppercase). No separate `su`, `cd` or manual SHA-256 entry is needed. The updater reads the sibling `.sha256` manifest, checks its filename, verifies the UPG length (27484 or 27740 bytes) and SHA-256 before writing. Missing or invalid manifest or mismatching image blocks writing. The checksum must come from the trusted matching build; it is not a digital signature. Explicit `--sha256` remains supported for compatibility.

Do not interrupt power during transfer. Loader success is not flash readback verification. On timeout or interrupted transfer, do not power-cycle or retry blindly; `--resume` is not part of the normal command. Verify adapter communication and vehicle functions after successful update.

## Status

Updater change: [6f887e3](https://github.com/14vvp93/mt8163_canbus/commit/6f887e3af81f4827d7278a5be9bce20e6e248513). The simplified command has not yet been verified on the owner's head unit. Candidate #107 remains BENCH-UNQUALIFIED; physical recovery, loader acceptance and functional verification are not established for this candidate. See [field IAP evidence](N12_PYTHON_IAP_FIELD.md). The installed firmware and Android tools are unchanged by this documentation.

## Candidate #107 size correction

Owner measured 27740 bytes and matching manifest SHA256 `fcc9146af5e9f3522c5bfafef0de66dd51b7cf4c6af4278446ac0b6194adfd90`. The old 27484-byte-only host check rejected it before UART access. Commit 4ecacc0 allows both known lengths and reports size/hash failures separately. The integration workflow confines application changes to offsets 0x2800–0x97ff and independently validates the UPG payload length and checksum. This is software evidence only, not physical loader acceptance. Replace the local update.py with the revised updater; command unchanged.
