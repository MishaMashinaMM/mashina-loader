# MASHINA LOADER v0.1.0-experimental — release candidate

First resident USB firmware installer for FM1, derived from upstream m-bootloader 3.1 (MIT), with MASHINA's standard USB installer (GPL-3.0-only). This preparation is for an experimental public release; not yet a stable release.

## Verified hardware (2026-12-27)

- Old FM1 NOR 856014: stock → official m-bootloader → resident, exact non-boot preservation, normal app startup and REC download mode.
- USB STICK option and BOOT APP with no USB, missing LOADER.BIN and corrupt APP1 CRC.
- Cold powered-USB launch without M-Flasher, automatic backup, SAMPLER → MASHINA full install, successful normal boot and repeat independent USB launch.
- P9B common installer also worked on both original stock and official m-bootloader configurations.
- Independent XIAO hardware ROM recovery and actual stock bootloader restoration with full-chip byte match passed on the old-chip unit.

## Still experimental

- New NOR B36014 is enabled in the standard installer but not physically verified.
- Direct stock → resident initial installation has not yet been physically tested; the verified route has the intermediate official m-bootloader step.
- No test of an intentional interrupted write or of MIDI mode on the resident variant. Not a promise of compatibility with every possible FWSC layout/device or source firmware.
- Initial install requires a PC; subsequent normal USB firmware changes do not. XIAO not required when ordinary ROM entry works.
- The backup requires a contiguous free cluster run and is not automatically restored from USB. A trusted APP1 loader is required; CRC is not a signature.

## Exact tested binaries

The package must distribute the same tested resident and LOADER.BIN bytes from Actions run 52114374745, source commit e6ef90b6c0ba135f4c32b20b6f65bc9ee645e553; the preparer refuses any checksum mismatch. Complete compressed payload: 15,664 / 16,112 bytes (448 spare). Stage 0 code hash compared equal to pinned upstream baseline.

Read [installation](INSTALLATION.md) and [everyday use](USER_MANUAL.md). The [full physical test record](TESTING_RESIDENT_BOOT.md) documents the scope.

Source: https://github.com/MishaMashinaMM/mashina-loader/tree/e6ef90b6c0ba135f4c32b20b6f65bc9ee645e553
Upstream: https://github.com/jvitkauskas/m-bootloader/tree/6e6aeaa62cda3bcb8dc6487d684b00c6f480379f
