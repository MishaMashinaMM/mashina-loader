> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Development history and technical reference

This is the archived development-focused README, preserved for contributors and reproducibility. For current installation and everyday usage, see [README](../../README.md), [installation](../INSTALLATION.md), and [user manual](../USER_MANUAL.md). Historical test instructions are not user installation instructions.


A standalone firmware-selection and recovery system for M-VAVE FM1. Installs compatible FM1 `.fwsc` packages directly from a powered USB stick, independently of whatever musical firmware is currently installed, while preserving the recovery bootloader and the unit's hardware identity.

**Current milestone: v0.1.0 release preparation — standalone USB installation passed on two old-chip FM1 units (2026-12-27).** Direct installation of resident bootloader 3.1-6e6aeaa-d-ml10 over either the original stock bootloader or official m-bootloader passed, with no intermediate write required. Normal app boot and ROM recovery remain available. Automatic backup and firmware switching from USB without a PC passed; the cleaned-up public USB stage also passed on the second unit. [Full hardware test record](../TESTING_RESIDENT_BOOT.md).

The release package uses the exact tested resident boot and updated USB stage, not a fresh untested rebuild. New NOR B36014 standard installer write support remains enabled but has not been physically tested.

### Installation and usage

- [One-time computer installation guide](../INSTALLATION.md)
- [Everyday standalone USB user manual](../USER_MANUAL.md)
- [Release notes and hardware limitations](../RELEASE_NOTES.md)

A separate release-preparation workflow packages the exact hardware-tested binaries, documentation and corresponding source; it does not publish a GitHub release.

### Routine use after installing the resident bootloader

1. On a FAT32 USB stick keep the trusted matching `LOADER/LOADER.BIN`, original `.fwsc` files in `FIRMWARE/`, and sufficient free space for numbered 1 MiB raw backups.
2. With FM1 off, attach the powered OTG adapter and stick. Hold PLAY while switching on; release it as soon as the recovery menu appears.
3. Highlight **USB STICK** and briefly press/release PLAY. The firmware browser appears.
4. Turn SELECT or use OCT+/OCT- to browse; press/release PLAY to validate the selected file and create the automatic backup.
5. At BACKUP MATCH OK, review the package and backup path. Press/release PLAY again within 120 seconds to install, or OCT to return. A timeout returns to the browser. Do not remove the stick or interrupt power during writing.
6. At INSTALL OK, switch off, disconnect the OTG adapter, then switch on normally to start the selected firmware.

No PC, M-Flasher or XIAO is needed for this routine operation. Normal power-on still starts the installed firmware. REC at cold startup enters ROM download mode (connect the PC data cable before power-on), or select DOWNLOAD MODE in the recovery menu. The experimental XIAO is an independent fallback, not a normal accessory. The original musical firmware does not need modification. This accepts supported compatible FM1 package layouts, not arbitrary raw files or packages requiring a bootloader replacement. Back up musical projects separately where appropriate.

## Standard installer

The common installer derives its sector plan from the validated FM1 package, not a list of firmware names, release numbers, source firmware tags or storage ABIs:

- Write `flash.bin` bytes from 0x4000 to the declared aligned application-image end.
- Accept explicitly addressed, sector-aligned type-101 resources only when fully contained in validated package data-region descriptors, without overlap or protected-region access. Never execute the embedded OTA program. Reject unknown or unsupported members.
- Check model (FM-1 / MiniFM alias), physical geometry, package and device key, outer directory, application file CRCs, written member CRCs and sector integrity. No valid *current* application is required.
- Preserve all sectors outside the package's allowed ranges; no inferred format, migration or extra reset. This mirrors standard desktop flashing rather than promising that arbitrary old project/sample data will work in the new firmware.
- Protect the boot head and final per-unit reserve, require exact full-chip backup preflight and a separate physical write confirmation, read back all 256 sectors.

The standard experimental RAM writer supports both known 1 MiB NOR parts (JEDEC 856014 and B36014) using the same upstream NOR commands, geometry, protection checks, and exact-backup/write-confirmation gates. Old-chip writes have been physically exercised; new-chip writes are enabled but not yet physically validated by this project. M-Flasher v0.13.0 identifies both parts, and its pinned upstream NOR implementation uses the same page-program and sector-erase protocol. Unknown JEDEC IDs and protected flash states are rejected. The browser reads original `.fwsc` filenames from `/FIRMWARE` on a FAT32 stick, without renaming. Six filenames are visible at once; turn SELECT clockwise/counterclockwise or press OCT+/OCT- to move. The alphabetical browser caches 12 files at a time and loads the next/previous batch at its boundaries; there is no fixed directory file-count limit. Only the selected file is opened, after its directory entry and uniqueness have been rechecked across all batches. A single PLAY press and release selects the highlighted file for validation. The separate P8 artifact still uses a manually supplied `LOADER/BEFORE.BIN`, otherwise it shows a read-only `DRY RUN OK`. The P9B artifact instead creates a new `LOADER/BACKnnnn.BIN` automatically once a compatible changed package is selected, and ignores BEFORE.BIN. It reopens and checks the same session backup on later selections; no second backup is created until a new session. No flash write is authorized until the second PLAY press/release and final full backup comparison succeed. For an actual install, the exact full-chip USB backup and a second, separate PLAY press/release on the confirmation screen remain mandatory (no long hold). From either the dry-run or confirmation screen, press and release OCT- or OCT+ to return to the list, or wait 120 seconds for automatic return. The previous file remains highlighted; every selection runs a fresh validation. The browser itself has no idle timeout. Raw on-stick backup creation, integrated P9B and resident cold-boot installation are physically validated on the owner's old-chip FM1. The independent boot-only recovery was also physically validated. Independent mask-ROM entry and two byte-identical full recovery dumps passed on the owner's XIAO RP2040 Transporter (2026-12-27). An unsupported package is rejected rather than treated as silently compatible. The separate historical P9B RAM artifact is not a bootloader; use the prepared release's PC/MASHINA-LOADER.boot for installation.


## Preparing the USB stick

Use FAT32 and keep at least 16 MiB (about 17 MB) of free space as practical headroom for automatic backups. Each full FM1 backup occupies exactly 1 MiB (1,048,576 bytes); previous backups are never automatically deleted. This recommendation is not a hard minimum or a guarantee of contiguous space: the current writer needs a contiguous free cluster run large enough for the backup and an available directory-end entry in `LOADER`. If backup allocation fails, no FM1 flash writes are authorized. Copy the stick's contents and important backups to a PC, try another FAT32 stick, or after safely copying all contents, reformat and copy them back (formatting erases the stick). Do not bypass backup creation. Keep copies of important raw backups off the stick.

## Phase 8 — real installer from USB

The USB stick now carries the actual installer in `LOADER/LOADER.BIN` (FM1 APP1 trailer, CRC16, at most 32 KiB), plus untouched firmware packages under `FIRMWARE/`. The same C USB transport that passed P2 loads this image directly to the tested RAM-app address 0x01C30000. A separate PC-started harness at 0x01C48000 checks its exact SHA-256 and launches it without another PC handoff prompt. The second stage is the standard browser and installer, not a dummy fixture. P8 without a manually supplied backup permits dry run only; P9B creates and verifies its own backup. The resident derivative uses the same bounded USB read path and the APP1/board/CRC check; the Phase 10 build now passed this path from a cold start on the old chip. A CRC is corruption detection, not authentication: only use a trusted project LOADER.BIN on the stick.

See [Phase 8 chain test](TESTING_USB_CHAIN.md). The subsequent Phase 10 resident build retained normal app boot and ROM download mode on the test FM1.

## Roadmap

| Phase | Deliverable | Gate |
|---|---|---|
| 1 | USB host, FAT32, exact-byte verified RAM fixture | Cross compilation and actual FM1 test, no flash writes |
| 2 | Bootloader USB bootstrap replacing the SD-card entry; separate RAM installer on stick | Compressed **complete** bootloader fits original slot; ROM recovery remains accessible |
| 3 | Read-only `.fwsc` inspection and compatibility policy | Reject wrong board/key, malformed packages, conflicting regions |
| 4 | Verified application-only installer | Hardware flash safety, full per-device backup, first controlled installation and recovery |
| 5 | Native FWSC browser, single standard installer, optional backup/restore | Physical testing of the common engine, cold boot, and independent recovery |

No modification to any existing MASHINA firmware is required for the final bootloader design. Support is determined by validated package layout and hardware, not by a per-firmware allowlist; physical validation of the common engine and P9B automatic backup has passed on the owner's old-chip FM1 with stock, official m-bootloader and resident MASHINA LOADER. Neither the original FM1 factory bootloader nor unmodified m-bootloader provides this USB-stick boot path. The USB-capable derivative provides standalone access and preserves the unit key/reserve. Direct installation over both stock and official m-bootloader passed on two old-chip units. No intermediate installation is required.

## Hardware test result

Phase 1 passed on a real FM1 running MASHINA HYBRID: the screen reported `USB RAM EXEC OK`, and the original firmware booted and worked after a power-cycle. This confirms the exact stage fixture path, not a persistent USB bootloader or firmware installation.

Phase 2 uses a pinned m-bootloader baseline and an FM1-only USB replacement for the SD entry. A separate Actions job measures the complete compressed boot payload against the original limit; it publishes only size reports and logs, never bootloader binaries. The [latest size job passed](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/52092221167) for P9B build ac016d5: 2,776 bytes stage 0 + 12,892 compressed bytes stage 1 = **15,668 / 16,112 bytes**, leaving 444 bytes. That historical size-only output is not flashable; the separate Phase 10 experimental artifact is described above. The maximum-size (32 KiB) RAM stage fixture was successfully verified and executed on physical FM1. Post-test original firmware restart has not yet been separately reported. See [Phase 2 testing](TESTING_PHASE2.md).

## Historical development phases (3–8)

The following entries describe the state at those earlier tests. The later Phase 10 hardware results above supersede historical pending-recovery and resident-boot statements.

## Phase 3a — read-only package inspector

A portable streaming parser checks FM1 UFW identity, header, directory, member bounds, raw flash.bin CRC and the inner flash header CRC, without accessing device flash or executing package code. Other raw CRC mismatches are diagnostic only. It deliberately does not yet establish app layout, chip-key compatibility or write safety. [Phase 3 test instructions](TESTING_PHASE3.md).

## Phase 3b — inner application inspection

Phase 3a passed on physical FM1. Phase 3b verifies the package's key record, decrypted CRC-bearing app files and known single-bank FM1 layout; it does not compare the physical device key or authorize writes. [Phase 3b test instructions](TESTING_PHASE3B.md).

## Phase 3c — physical FM1 compatibility check

P3b passed on a real FM1. P3c extends the read-only test to the actual JEDEC capacity, physical eFuse-derived key, existing boot head and current app's encrypted headers. No flash or eFuse program operations are present. [Phase 3c hardware test](TESTING_PHASE3C.md). It is not an install authorization. P3c passed on physical FM1 with matching keys, JEDEC `856014`, and 1 MiB capacity.

## Phase 4a — read-only installation plan

The first plan is deliberately limited to the known HYBRID clean-install layout on both package and target. It checks raw sector CRC32 fingerprints for 143 application sectors and counts nonblank sectors in the four documented reset locations. The boot head and device-specific reserve are excluded. CRC matches are diagnostic, not installation authorization. No flash writes. Hardware test passed: 143 sectors checked (127 different fingerprints, 16 matching), all four reset sectors nonblank, HYBRID profile matched. This is not write authorization. See [Phase 4a hardware test](TESTING_PHASE4A.md).

## Phase 4b — read-only backup preflight and experimental writer

The distributed Phase 4b probe is read-only and compares the complete backup against physical flash while USB is active. Hardware test passed: exact full backup match, 127 application sectors to write, four reset sectors to erase, USB and flash read OK. No writes. The compile-only writer is limited to the tested JEDEC 856014 / HYBRID profile and requires a byte-exact full per-unit backup, a full preflight and a separate second PLAY hold. Stock bootloader REC recovery is not established; **do not run the write-enabled build.** It writes only the known HYBRID app/reset sectors and verifies all 256 physical flash sectors against the package or backup. This is experimental; power interruption may need PC recovery. No bootloader modification. [Phase 4b test instructions](TESTING_PHASE4B.md).

## Phase 4c — constrained sector write test

At the owner's request the independent recovery check is postponed for an experimental one-sector erase/restore only. Both NOR erase and page-program paths are constrained at compile time to HYBRID reset sector 0xD6000. Hardware test passed: the nonblank sector was erased, restored and all 256 sectors matched the original backup byte-for-byte. No app or boot writes. Full install and bootloader replacement remain separate gates. [Test instructions](TESTING_PHASE4C.md).

## Phase 4d — first full application-only write (experimental)

The P4c test passed including normal HYBRID reboot. A separate named P4d artifact is available only for the same backed-up physical FM1 and HYBRID-to-HYBRID clean installation. Independent recovery is unverified on stock bootloader: the owner must explicitly accept the risk before performing any writes. Physical test passed: 127 app sectors written, four reset sectors erased, all 256 sectors verified, stock boot and reserve unchanged. HYBRID booted and played factory sounds after restart, consistent with the requested clean install. The stock boot and unit reserve remain never-writable. [Testing procedure and limitations](TESTING_PHASE4D.md).

## Phase 5a — HYBRID to MASHINA (experimental)
P3c hardware confirmed package FM-1_924 (MASHINA v1.1), package/device key 980F, JEDEC 856014 and stock boot/key layout. P5a is a separate RAM build allowing only the exact HYBRID source tag and MASHINA LIB96/MPS2 ABI target tag, with the same application range and a different reset policy (0xA0000, 0xA1000). The exact v1.1 identity, 32-byte tags, geometry and key are checked before authorization. Residual flat-project ownership outside the two reset markers is rejected before writing. The two target markers are erased before the application header is committed; all other non-app sectors are preserved through readback. This follows the destination firmware's documented loader reset set, while retaining the P4d header-last protocol. No permanent loader or universal policy yet. The physical P5a run was rejected before any writes because sample data matched the stale-marker predicate; see P5b for the corrected policy. Stock external recovery is still unverified. [Test instructions](TESTING_PHASE5A.md).

## Phase 5b — clean destination flat-project pool (experimental)

P5a safely refused the physical HYBRID-to-MASHINA transition: foreign sample bytes can match the conservative torn-FPS1 predicate of v1.1's first-boot formatter. P5b explicitly authorizes a clean reset of the destination's complete 32-sector project pool (0xA0000–0xBFFFF) and both ownership-witness sectors (0xD8000/0xD9000), derived from `mashina-fm1-fw` v1.1 `firmware/src/flat_project_store.c` and `project_refs_init.c`. This is a deliberate extension beyond the upstream two-marker updater, restricted to exact HYBRID → FM-1_924, not a general updater or a same-family update. Only dirty sectors are erased; the full intended flash is sealed and read back, all other non-app sectors remain unchanged until the new app performs its native first-boot initialization. Physical P5b result (2026-12-22): owner reported expected installation/verification and successful MASHINA v1.1 boot after restart on the stock bootloader. Owner subsequently confirmed saving and loading projects after power cycle: writable destination storage initialization passed. Exact final sector counts have not been separately reported. This establishes the first cross-family USB application flash and boot, not persistent loader startup, recovery after interruption, or general package compatibility. [Test instructions](TESTING_PHASE5B.md).

## Phase 6 — outside-ecosystem firmware inspection (historical)

**Dedicated SUM-1 write testing was discontinued at the owner's request.** The P6b code and instructions are retained for reproducibility, not for continued hardware testing.

P3c device verification physically passed for SUM-1, identity FM-1_8915, key 980F, JEDEC 856014 and one MiB stock boot layout. P6b restricts the first write test to MASHINA LIB96/MPS2 → exact official SUM-1 v0.8.11 package (SHA-256 check, twice before physical authorization). The audited SUM-1 source at [17ffc4b](https://github.com/grownseed/sum-1/tree/17ffc4bdc221f33b8ce4a71a9e9c134265150f45) and pinned Felucca BSP [1469240](https://github.com/hugelton/felucca-bsp/tree/1469240242ff4bd7a5d8b0fe4ea910cb3c894daa) confirm the same app range 0x4000–0x92FFF and no MASHINA layout tag. Only SUM-1's documented scenes/preferences sectors FC000, FD000 and FE000 can be cleared; other non-app sectors remain unchanged by the installer. This is an explicitly clean application install, not a universal installer or the native updater's OTA staging flow. Independent recovery is still unverified. [Phase 6b test instructions](TESTING_PHASE6B.md).

## Build and test

- `make phase7a-test`: standard package planner and full-chip NOR simulation across variable layouts; no named firmware profiles.
- `make phase7a-ram`: experimental standard RAM installer, artifact `mashina-loader-standard-FWSC-EXPERIMENTAL`. [Scope and safety](TESTING_STANDARD.md).
- `make phase7b-test`: native VFAT directory, long filename, paged sorting beyond 32 entries, quadrature SELECT, PLAY/OCT controls, viewport and both NOR allowlist tests.
- `make phase7b-ram`: standard RAM installer with original filename selection, artifact `mashina-loader-browser-FWSC-EXPERIMENTAL`. [Read-only hardware test procedure](TESTING_BROWSER.md).
- `make phase8-test`: loader image CRC/board/ABI, exact bounds and APP1 packaging checks.
- `make phase8-ram`: matched USB bootstrap and actual `LOADER/LOADER.BIN` artifact, `mashina-loader-usb-chain-EXPERIMENTAL`.
- The CI builds the matched Phase 8 RAM chain; earlier build targets remain for reproducibility. The independent size job measures the resident candidate but never publishes a flashable bootloader.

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
- [Actions](https://github.com/MishaMashinaMM/mashina-loader/actions): the current browser-equipped standard installer workflow publishes the RAM binary, build log, source commit and scope/safety instructions. Earlier probe/fixture artifacts are historical and must be matched within their original run.

See [Phase 1 testing](TESTING.md), [architecture and safety gates](ARCHITECTURE_HISTORY.md) and [source provenance](../PROVENANCE.md). Never use a conventional firmware installer for the RAM probe.

## Credits

MASHINA LOADER is an independent MASHINA project. The resident boot component builds on [m-bootloader](https://github.com/jvitkauskas/m-bootloader) by jvitkauskas (MIT). The RAM proof reuses MASHINA's tested Felucca/JIANT USB host driver and FAT32 reader; the earlier USB host work comes from PHREAK by dag. Original source notices are retained. See provenance for exact revisions.

Source code in this repository is licensed GPL-3.0-only (derived from the existing MASHINA stack). No third-party musical firmware packages or device dumps are bundled.
