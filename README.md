# MASHINA LOADER — universal FM1 firmware loader (experimental)

A standalone firmware-selection and recovery system for M-VAVE FM1. The target is to install compatible FM1 `.fwsc` packages directly from a powered USB stick, independently of whatever musical firmware is currently installed, while preserving the recovery bootloader and the unit's hardware identity.

**Current milestone: Phase 1 hardware pass; Phase 2 size check passed, RAM hardware test next.** This repository does not yet contain a bootloader approved for flashing or a universal firmware installer. No flash erase/program code is linked into the initial probe, no `.fwsc` is produced, and its USB transport is read-only. The probe accepts only its companion build-specific fixture file; it does not run arbitrary USB programs. Power-cycle to return to your existing firmware.

## Roadmap

| Phase | Deliverable | Gate |
|---|---|---|
| 1 | USB host, FAT32, exact-byte verified RAM fixture | Cross compilation and actual FM1 test, no flash writes |
| 2 | Bootloader USB bootstrap replacing the SD-card entry; separate RAM installer on stick | Compressed **complete** bootloader fits original slot; ROM recovery remains accessible |
| 3 | Read-only `.fwsc` inspection and compatibility policy | Reject wrong board/key, malformed packages, conflicting regions |
| 4 | Verified application-only installer | Hardware flash safety, full per-device backup, first controlled installation and recovery |
| 5 | Menu, third-party compatibility matrix, optional backup/restore | Physical testing firmware switches and interrupted writes |

No modification to any existing MASHINA firmware is required for the final bootloader design. Support for non-MASHINA firmware is a goal, not a blanket guarantee: only tested compatible packages may be installed. The original FM1 factory bootloader cannot by itself provide a USB-stick boot menu; a separate resident bootloader is required for firmware-independent access.

## Hardware test result

Phase 1 passed on a real FM1 running MASHINA HYBRID: the screen reported `USB RAM EXEC OK`, and the original firmware booted and worked after a power-cycle. This confirms the exact stage fixture path, not a persistent USB bootloader or firmware installation.

Phase 2 uses a pinned m-bootloader baseline and an FM1-only USB replacement for the SD entry. A separate Actions job measures the complete compressed boot payload against the original limit; it publishes only size reports and logs, never bootloader binaries. The [size job passed](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/51053886490): 2,776 bytes stage 0 + 12,906 compressed bytes stage 1 = **15,682 / 16,112 bytes**, leaving 430 bytes. The candidate is not authorized for flashing. The next test reuses the C bootstrap in a RAM-only harness with the maximum-sized (32 KiB) exact-allowlisted stage fixture. See [Phase 2 testing](docs/TESTING_PHASE2.md).

## Build and test

- `make test`: host-side read-only FAT32 tests (ASan/UBSan).
- `make cross TOOLCHAIN=/path/to/pi32v2-llvm`: real FM1 RAM probe + matching fixture, with ELF RAM bounds checks. The pinned cross-toolchain is configured in GitHub Actions.
- `make phase2-ram TOOLCHAIN=/path/to/pi32v2-llvm`: Phase 2 RAM-only bootstrap test plus exact 32 KiB fixture; artifact `mashina-loader-phase2-RAM-ONLY`.
- [Actions](https://github.com/MishaMashinaMM/mashina-loader/actions): when the Phase 1 job passes, its `mashina-loader-phase1-RAM-ONLY` artifact contains the probe, fixture, build log, source commit and testing instructions. Download both binaries from the **same artifact**.

See [Phase 1 testing](docs/TESTING.md), [architecture and safety gates](docs/ARCHITECTURE.md) and [source provenance](docs/PROVENANCE.md). Never use a conventional firmware installer for the RAM probe.

## Credits

MASHINA LOADER is an independent MASHINA project. The planned resident boot component is based on the documented interfaces of [m-bootloader](https://github.com/jvitkauskas/m-bootloader) by jvitkauskas (MIT). The RAM proof reuses MASHINA's tested Felucca/JIANT USB host driver and FAT32 reader; the earlier USB host work comes from PHREAK by dag. Original source notices are retained. See provenance for exact revisions.

Source code in this repository is licensed GPL-3.0-only (derived from the existing MASHINA stack). No third-party musical firmware packages or device dumps are bundled.
