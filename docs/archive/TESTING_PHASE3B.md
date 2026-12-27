> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 3b — read-only decrypted application inspection

**No SPI flash reads or writes; no package code execution.** The source of all metadata is the firmware file on USB. The package key is not a physical-device eFuse key comparison. This test does not authorize installation.

1. Keep the same working `LOADER/TEST.FWS` on the FAT32 stick (a renamed copy of the real firmware package). Extract the successful `mashina-loader-phase3b-RAM-ONLY` artifact and copy the .bin next to M-Flasher.
2. Enter Download mode with the PC and no powered OTG. Only use:
   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-phase3b-ram.bin --addr 0x01C30000
   ```
3. MASHINA LOADER P3B appears. **Within 120 seconds** unplug the PC, attach powered OTG and the stick, release PLAY if held then hold for about a second. Wait for both package verification and the second decrypted application read; it may take longer than P3a.
4. Success is `FWSC APP OK`, identity, package key, app and cfg byte count, `APP FILE CRCS AND LAYOUT OK`, and diagnostic area CRC. Report the whole screen, including errors. On the HYBRID builder's documented single-bank layout the package key is normally 980F and app slot 0x54A90 (346768 B). If another package rejects, do not flash it: Phase 3b intentionally only supports the known initial profile.
5. Disconnect the stick, restart and verify the original firmware.

## Scope

The same portable parser used by host tests checks the outer UFW container first, all four known top-level JLFS record CRCs, plain isd_config blob/header key CRC, expected 1 MiB layout and 4 KiB sectors, single-bank area at 0x4000, fixed final unit reservation, application entry bounds, nonoverlapping file and region ranges, PRCT and VM/BTIF/USR presence, and every decrypted CRC-bearing file in the application's declared area (including app.bin and cfg_tool.bin). It calculates the application area CRC separately as a diagnostic because it is not universally the acceptance check. A MASHINA layout tag, if present, is informational only.

Remaining gates: nested cfg/resources and other nonstandard layouts, actual target device identity/key/geometry comparison, flash-erase/write range planning and verification, recovery safety, stage-2 build/bootloader test. Dual-bank and nonstandard flash layouts excluded by policy for this experiment. The package can still be untrusted or wrong for the specific device even if checksums match.

## Hardware result

2026-12-22: owner confirmed `FWSC APP OK` on the physical FM1 (HYBRID package test). Inner application and initial single-bank layout passed. The full display values and post-test restart were not separately reported.
