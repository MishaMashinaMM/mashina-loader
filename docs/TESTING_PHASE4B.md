# Phase 4b — EXPERIMENTAL first controlled USB install

**This RAM program DOES write flash after explicit confirmation.** It is not a production installer and must be tested only on the same backed-up FM1, with the original stock bootloader intact. No other firmware family or JEDEC chip is supported in P4b. The v0.13.0 M-Flasher device backup was reported verified against chip CRC32, with original bootloader stock and application OK. The actual chip is 0x856014. Keep binary and JSON private on the PC and keep a second copy. Export any musical projects needed separately as MSB.

## Prepare the stick

Use the same FAT32 stick and known HYBRID package as P4a. Copy the verified full 1,048,576-byte raw backup from this **same** physical FM1 to the stick, renamed `BEFORE.BIN`. Expected FAT32 short paths:

- `LOADER/TEST.FWS` — original HYBRID fwsc copy used in the read-only tests.
- `LOADER/BEFORE.BIN` — exact M-Flasher backup copy (not a firmware package or MSB).

Do not boot the musical firmware between the backup and this test; if its storage changes, the exact match check correctly refuses to write. Re-enter download mode and take a fresh verified backup if needed. Never copy another unit's raw image.

## Run

Download the `mashina-loader-phase4b-EXPERIMENTAL-WRITES` artifact from a successful Actions build. Extract and copy the bin next to M-Flasher. Confirm the SOURCE-COMMIT and SHA256SUMS. With the test FM1 in PC download mode:

```powershell
.\m-flasher.exe run-ram .\mashina-loader-phase4b-ram.bin --addr 0x01C30000
```

Within 120 seconds, disconnect the PC USB, connect the powered OTG and stick, hold PLAY for one second. **This first hold does not authorize any writes.** Allow sufficient time for full backup and FWSC scans. The chip is initialized before USB so the exact comparison also exercises alternating USB and SPI reads.

Only if `BACKUP MATCH OK` appears with the expected application and reset counts, the user can choose to install by releasing PLAY and holding it again for two seconds (120-second confirmation limit). From this point installation is destructive: power and USB must remain stable. If not ready, do not confirm; wait for timeout or power off while still at the confirmation screen. Any preflight refusal occurs before write-enable.

P4b requires an exact match of every current flash byte to the backup, validates the package and current HYBRID tag, rechecks source sector CRC32, records SHA-256 fingerprints of intended final sectors and refuses protected flash rather than writing status registers. Only 4 KiB sectors in the application range [0x4000,0x93000) are replaced, and only four existing HYBRID clean markers (0xD6000,0xD7000,0xFC000,0xFD000) are erased. App body first, reset sectors next, app header last. No writes to stock bootloader, config/key record, device identity/final reserve or other areas. No package-supplied updater is executed. The SHA-256 seals prevent source changes between passes; they are not publisher authenticity.

After each 4 KiB erase the sector must read back all FF, then exactly matching programmed bytes. After installation verify every one of the 256 physical flash sectors against the appropriate expected bytes (actual FWSC source, erased reset sectors, or backup). No normal boot is attempted by the RAM program.

Expected final screen: `INSTALL OK`, `APP WRITTEN` (likely 127 if same image and prior firmware state), `RESET ERASED` (likely 4), `VERIFIED SECTORS: 256`, `BOOT AND RESERVE UNCHANGED`, `FULL BYTE READBACK OK`. Report exact screen, remove stick, power-cycle, check HYBRID ABOUT/version and basic audio, keys, knobs, presets and MIDI.

## Failure / recovery

If the preflight is rejected, no write commands have been issued. Note screen and power-cycle. If `INSTALL STOPPED` or interruption occurs after confirmation, flash may be incomplete; do not try to boot it normally. Disconnect the stick, enter the original FM1's PC download mode via its hardware recovery entry, connect M-Flasher, and keep the verified original backup available for same-unit restoration. Contact the project before restoring if there is any uncertainty. The separate stock bootloader and final reserve are kept out of all erase/program ranges, but interruption handling and stock recovery after actual partial app writes have **not** been demonstrated. No automatic rollback, no bootloader flash, no updater-record cleanup in this test. Power loss can require a PC restore, even with the backup.

Keep the USB backup copy private; remove it from the stick once testing is complete. Do not distribute raw backups with artifacts.
