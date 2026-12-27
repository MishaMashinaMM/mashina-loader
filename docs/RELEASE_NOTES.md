# MASHINA LOADER v0.1.0 — first public version

Resident USB firmware installer for M-VAVE FM1. A derivative of upstream m-bootloader 3.1 (MIT) plus the MASHINA standard USB installer (GPL-3.0-only).

## Hardware test results — 2026-12-27

- Two FM1 units with old NOR 856014: one-time M-Flasher installation directly over official m-bootloader and directly over original stock bootloader both passed. No intermediate bootloader is needed.
- Verified four-sector boot writes, normal app startup, cold REC ROM entry (PC data cable connected before power-on), and recovery menu DOWNLOAD MODE.
- First unit: post-write flash matched pre-write backup across all non-boot bytes. Second unit: after normal app startup only 47 non-boot bytes differed, in the alternate global-settings sector 0xFD000, consistent with an application settings write; the entire remaining non-boot area matched. 
- USB STICK option, safe failure for missing stick, missing LOADER.BIN and incorrect APP1 checksum.
- Cold powered USB launch without PC, automatic backup, complete SAMPLER → MASHINA installation, restart and repeat USB launch. This also passed on the second unit with the cleaned-up public USB stage.
- P9B common installer previously worked under both original stock and official m-bootloader. Earlier MASHINA-family installs, backup verification, paged browsing, cancel and timeout passed.
- Independent XIAO ROM recovery and actual stock bootloader restoration from official m-bootloader with full-chip byte match passed on the first old-chip unit.

## Limitations

- New NOR B36014 support is enabled but not physically tested. This remains a first-version release candidate, not a guarantee of all hardware/package combinations.
- No deliberate interrupted-write test. MIDI mode on the resident derivative is retained but not physically exercised. Not every possible FWSC layout is supported; incompatible packages are rejected. No per-firmware allowlist.
- Initial installation requires a computer; subsequent USB firmware changes do not. XIAO is not required for normal operation.
- Full raw backups require a contiguous free cluster run; arbitrary raw BIN restoration from USB is not supported. Use trusted LOADER.BIN only; CRC is not authentication.

## Exact tested binaries

The package preserves the exact tested boot bytes from Actions run 52114374745 (project e6ef90b6c0ba135f4c32b20b6f65bc9ee645e553), and the updated USB stage from run 52118481696 (project 15f15340c7a858fb55f81aaf825b7bf388827dfd). The prep workflow refuses checksum mismatches. Boot compressed payload 15,664 / 16,112 bytes (448 spare) and same stage-0 code hash as pinned upstream. The USB stage update removes development-phase labels from the installer screens; the new-chip untested warning remains. No flash code change in that update.

Read [installation](INSTALLATION.md), [everyday use](USER_MANUAL.md) and [full physical test record](TESTING_RESIDENT_BOOT.md).

Source: https://github.com/MishaMashinaMM/mashina-loader
Upstream: https://github.com/jvitkauskas/m-bootloader/tree/6e6aeaa62cda3bcb8dc6487d684b00c6f480379f
