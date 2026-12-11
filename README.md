# MT8163 CANBUS

Independent firmware and Android host research for **Raise RZ-MZD05 / Pocket Link N12** on Mazda 3 BK (2007, ZJ-VE 1.4, manual, automatic climate control), MT8163 Android 9.

**Research only. No deployable firmware, no physical CAN transmission, no flashing approval.**

## Project layout

| Path | Purpose |
| --- | --- |
| [firmware/arm_probe](firmware/arm_probe) | C firmware models, HAL, passive runtime and tests |
| [android/core](android/core) | Portable Java 17 host core and JVM tests |
| [host](host) | Native UART session/telemetry and reference display/key models |
| [uart](uart) | Stock protocol parser, emulator and INFO gesture reference |
| [tools/reverse](tools/reverse) | Offline firmware analysis and UPG verification |
| [docs](docs) | Architecture, current status, roadmap and classified evidence |
| [scripts/test.sh](scripts/test.sh) | Reproducible offline C, ARM compilation, C/JS and Java tests |

## Start here

- [Current status](docs/STATUS.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Roadmap and recovery gate](docs/ROADMAP.md)
- [Migration manifest](docs/MIGRATION.md)
- [Research evidence](docs/research/README.md)
- [Development rules](AGENTS.md)

Run `bash scripts/test.sh` with C11 compiler, clang (ARM target), binutils Node.js 22 and JDK 17 on Linux. Android integration must retain minSdk 28.

The project is standalone research, not an Android APK. The eventual integration target is MT8163 Tools; production is unchanged.

Original evidence archive: [public_worker @ 8794b5e](https://github.com/14vvp93/public_worker/tree/8794b5ec1453aa452e69715e7d7fa41903d7782c/artifacts/AutoCan/research).
