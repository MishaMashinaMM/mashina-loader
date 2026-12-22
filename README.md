# MASHINA LOADER — universal FM1 firmware loader (experimental)

A standalone firmware-selection and recovery system for M-VAVE FM1. The target is to install compatible FM1 `.fwsc` packages directly from a powered USB stick, independently of whatever musical firmware is currently installed, while preserving the recovery bootloader and the unit's hardware identity.

**Current milestone: Phase 3c physical target comparison passed; Phase 4a hardware dry run passed and a verified full backup reported; Phase 4b physical full-backup preflight passed; Phase 4c physical one-sector erase/restore and normal boot passed; Phase 4d full HYBRID-to-HYBRID USB installation passed on stock bootloader; generic cross-family support is next (independent recovery unverified).** This repository does not yet contain a bootloader approved for flashing or a universal firmware installer. No flash erase/program code is linked into the initial probe (the separately compiled Phase 4b writer is not distributed), no `.fwsc` is produced, and its USB transport is read-only. The probe accepts only its companion build-specific fixture file; it does not run arbitrary USB programs. Power-cycle to return to your existing firmware.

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

Phase 2 uses a pinned m-bootloader baseline and an FM1-only USB replacement for the SD entry. A separate Actions job measures the complete compressed boot payload against the original limit; it publishes only size reports and logs, never bootloader binaries. The [size job passed](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/51053886490): 2,776 bytes stage 0 + 12,906 compressed bytes stage 1 = **15,682 / 16,112 bytes**, leaving 430 bytes. The candidate is not authorized for flashing. The maximum-size (32 KiB) RAM stage fixture was successfully verified and executed on physical FM1. Post-test original firmware restart has not yet been separately reported. See [Phase 2 testing](docs/TESTING_PHASE2.md).

## Phase 3a — read-only package inspector

A portable streaming parser checks FM1 UFW identity, header, directory, member bounds, raw flash.bin CRC and the inner flash header CRC, without accessing device flash or executing package code. Other raw CRC mismatches are diagnostic only. It deliberately does not yet establish app layout, chip-key compatibility or write safety. [Phase 3 test instructions](docs/TESTING_PHASE3.md).

## Phase 3b — inner application inspection

Phase 3a passed on physical FM1. Phase 3b verifies the package's key record, decrypted CRC-bearing app files and known single-bank FM1 layout; it does not compare the physical device key or authorize writes. [Phase 3b test instructions](docs/TESTING_PHASE3B.md).

## Phase 3c — physical FM1 compatibility check

P3b passed on a real FM1. P3c extends the read-only test to the actual JEDEC capacity, physical eFuse-derived key, existing boot head and current app's encrypted headers. No flash or eFuse program operations are present. [Phase 3c hardware test](docs/TESTING_PHASE3C.md). It is not an install authorization. P3c passed on physical FM1 with matching keys, JEDEC `856014`, and 1 MiB capacity.

## Phase 4a — read-only installation plan

The first plan is deliberately limited to the known HYBRID clean-install layout on both package and target. It checks raw sector CRC32 fingerprints for 143 application sectors and counts nonblank sectors in the four documented reset locations. The boot head and device-specific reserve are excluded. CRC matches are diagnostic, not installation authorization. No flash writes. Hardware test passed: 143 sectors checked (127 different fingerprints, 16 matching), all four reset sectors nonblank, HYBRID profile matched. This is not write authorization. See [Phase 4a hardware test](docs/TESTING_PHASE4A.md).

## Phase 4b — read-only backup preflight and experimental writer

The distributed Phase 4b probe is read-only and compares the complete backup against physical flash while USB is active. Hardware test passed: exact full backup match, 127 application sectors to write, four reset sectors to erase, USB and flash read OK. No writes. The compile-only writer is limited to the tested JEDEC 856014 / HYBRID profile and requires a byte-exact full per-unit backup, a full preflight and a separate second PLAY hold. Stock bootloader REC recovery is not established; **do not run the write-enabled build.** It writes only the known HYBRID app/reset sectors and verifies all 256 physical flash sectors against the package or backup. This is experimental; power interruption may need PC recovery. No bootloader modification. [Phase 4b test instructions](docs/TESTING_PHASE4B.md).

## Phase 4c — constrained sector write test

At the owner's request the independent recovery check is postponed for an experimental one-sector erase/restore only. Both NOR erase and page-program paths are constrained at compile time to HYBRID reset sector 0xD6000. Hardware test passed: the nonblank sector was erased, restored and all 256 sectors matched the original backup byte-for-byte. No app or boot writes. Full install and bootloader replacement remain separate gates. [Test instructions](docs/TESTING_PHASE4C.md).

## Phase 4d — first full application-only write (experimental)

The P4c test passed including normal HYBRID reboot. A separate named P4d artifact is available only for the same backed-up physical FM1 and HYBRID-to-HYBRID clean installation. Independent recovery is unverified on stock bootloader: the owner must explicitly accept the risk before performing any writes. Physical test passed: 127 app sectors written, four reset sectors erased, all 256 sectors verified, stock boot and reserve unchanged. HYBRID booted and played factory sounds after restart, consistent with the requested clean install. The stock boot and unit reserve remain never-writable. [Testing procedure and limitations](docs/TESTING_PHASE4D.md).

## Phase 5a — HYBRID to MASHINA (experimental)
P3c hardware confirmed package FM-1_924 (MASHINA v1.1), package/device key 980F, JEDEC 856014 and stock boot/key layout. P5a is a separate RAM build allowing only the exact HYBRID source tag and MASHINA LIB96/MPS2 ABI target tag, with the same application range and a different reset policy (0xA0000, 0xA1000). The exact v1.1 identity, 32-byte tags, geometry and key are checked before authorization. Residual flat-project ownership outside the two reset markers is rejected before writing. The two target markers are erased before the application header is committed; all other non-app sectors are preserved through readback. This follows the destination firmware's documented loader reset set, while retaining the P4d header-last protocol. No permanent loader or universal policy yet. The physical P5a run was rejected before any writes because sample data matched the stale-marker predicate; see P5b for the corrected policy. Stock external recovery is still unverified. [Test instructions](docs/TESTING_PHASE5A.md).

## Phase 5b — clean destination flat-project pool (experimental)

P5a safely refused the physical HYBRID-to-MASHINA transition: foreign sample bytes can match the conservative torn-FPS1 predicate of v1.1's first-boot formatter. P5b explicitly authorizes a clean reset of the destination's complete 32-sector project pool (0xA0000–0xBFFFF) and both ownership-witness sectors (0xD8000/0xD9000), derived from `mashina-fm1-fw` v1.1 `firmware/src/flat_project_store.c` and `project_refs_init.c`. This is a deliberate extension beyond the upstream two-marker updater, restricted to exact HYBRID → FM-1_924, not a general updater or a same-family update. Only dirty sectors are erased; the full intended flash is sealed and read back, all other non-app sectors remain unchanged until the new app performs its native first-boot initialization. Physical P5b result (2026-12-22): owner reported expected installation/verification and successful MASHINA v1.1 boot after restart on the stock bootloader. Owner subsequently confirmed saving and loading projects after power cycle: writable destination storage initialization passed. Exact final sector counts have not been separately reported. This establishes the first cross-family USB application flash and boot, not persistent loader startup, recovery after interruption, or general package compatibility. [Test instructions](docs/TESTING_PHASE5B.md).

## Phase 6 — first outside-ecosystem firmware (experimental)

P3c device verification physically passed for SUM-1, identity FM-1_8915, key 980F, JEDEC 856014 and one MiB stock boot layout. P6b restricts the first write test to MASHINA LIB96/MPS2 → exact official SUM-1 v0.8.11 package (SHA-256 check, twice before physical authorization). The audited SUM-1 source at [17ffc4b](https://github.com/grownseed/sum-1/tree/17ffc4bdc221f33b8ce4a71a9e9c134265150f45) and pinned Felucca BSP [1469240](https://github.com/hugelton/felucca-bsp/tree/1469240242ff4bd7a5d8b0fe4ea910cb3c894daa) confirm the same app range 0x4000–0x92FFF and no MASHINA layout tag. Only SUM-1's documented scenes/preferences sectors FC000, FD000 and FE000 can be cleared; other non-app sectors remain unchanged by the installer. This is an explicitly clean application install, not a universal installer or the native updater's OTA staging flow. Independent recovery is still unverified. [Phase 6b test instructions](docs/TESTING_PHASE6B.md).

## Build and test

- `make phase6b-test`: SUM-1 plan, exact write set and streaming release-checksum tests.
- `make phase6b-ram`: experimental MASHINA → official SUM-1 v0.8.11 RAM installer.

- `make phase5b-test`: full destination clean-pool plan and simulated NOR checks.
- `make phase5b-ram`: experimental clean-pool HYBRID → MASHINA installer.

- `make phase5a-test`: synthetic cross-family plan and simulated NOR tests.
- `make phase5a-ram`: experimental HYBRID → MASHINA RAM installer; fresh exact backup and separate physical confirmation required.

- `make test`: host-side read-only FAT32 tests (ASan/UBSan).
- `make cross TOOLCHAIN=/path/to/pi32v2-llvm`: real FM1 RAM probe + matching fixture, with ELF RAM bounds checks. The pinned cross-toolchain is configured in GitHub Actions.
- `make phase4d-ram`: experimental full HYBRID-only installation target; separate physical confirmation and exact verified backup required.
- `make phase4c-ram`: constrained physical single-sector test, requires matching backup and confirmation.
- `make phase4b-writer-check`: writer cross-link/size check only; do not run.
- `make phase4b-test`: simulated NOR controlled-install tests.
- `make phase4b-ram TOOLCHAIN=/path/to/pi32v2-llvm`: read-only full-backup preflight RAM artifact.
- `make phase4-test`: host-side read-only dry-run plan tests.
- `make phase4a-ram TOOLCHAIN=/path/to/pi32v2-llvm`: RAM-only sector plan, artifact `mashina-loader-phase4a-RAM-ONLY`.
- `make phase3-test`: portable FWSC inspector synthetic outer and deep application tests.
- `make phase3c-ram TOOLCHAIN=/path/to/pi32v2-llvm`: read-only physical device comparison, artifact `mashina-loader-phase3c-RAM-ONLY`.
- `make phase3b-ram TOOLCHAIN=/path/to/pi32v2-llvm`: read-only deep application inspector, artifact `mashina-loader-phase3b-RAM-ONLY`.
- `make phase3-ram TOOLCHAIN=/path/to/pi32v2-llvm`: RAM-only package inspection, artifact `mashina-loader-phase3-RAM-ONLY`.
- `make phase2-ram TOOLCHAIN=/path/to/pi32v2-llvm`: Phase 2 RAM-only bootstrap test plus exact 32 KiB fixture; artifact `mashina-loader-phase2-RAM-ONLY`.
- [Actions](https://github.com/MishaMashinaMM/mashina-loader/actions): when the Phase 1 job passes, its `mashina-loader-phase1-RAM-ONLY` artifact contains the probe, fixture, build log, source commit and testing instructions. Download both binaries from the **same artifact**.

See [Phase 1 testing](docs/TESTING.md), [architecture and safety gates](docs/ARCHITECTURE.md) and [source provenance](docs/PROVENANCE.md). Never use a conventional firmware installer for the RAM probe.

## Credits

MASHINA LOADER is an independent MASHINA project. The planned resident boot component is based on the documented interfaces of [m-bootloader](https://github.com/jvitkauskas/m-bootloader) by jvitkauskas (MIT). The RAM proof reuses MASHINA's tested Felucca/JIANT USB host driver and FAT32 reader; the earlier USB host work comes from PHREAK by dag. Original source notices are retained. See provenance for exact revisions.

Source code in this repository is licensed GPL-3.0-only (derived from the existing MASHINA stack). No third-party musical firmware packages or device dumps are bundled.
