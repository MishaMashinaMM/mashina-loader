> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 9B — automatic raw backup + standard USB firmware install

P9A physically passed on the stock-bootloader FM1 (856014): the USB-made raw backup and independently read M-Flasher reference had identical SHA-256. This combines the already tested USB backup and standard firmware install. It is a RAM-only launch test; no permanent bootloader modifications. Old/new 1 MiB NOR write paths remain enabled with the standard gates; new-chip hardware remains unverified. Official m-bootloader and the resident derivative have subsequently passed old-chip tests.

**Physical result (2026-12-27, build ac016d5): PASS.** Owner reported all test steps passed and the new firmware runs after restart on the old-chip stock-bootloader FM1. No independent recovery or new-chip/m-bootloader hardware test is implied by this result. Subsequent tests also passed P9B RAM startup and actual SAMPLER installation under official m-bootloader, then cold resident USB startup, automatic backup, SAMPLER → MASHINA installation and repeat cold launch without a PC (build e6ef90b). See [resident USB boot](../TESTING_RESIDENT_BOOT.md).

## Hardware test

1. Download/extract the successful **mashina-loader-phase9b-AUTO-BACKUP-EXPERIMENTAL** artifact. Copy `mashina-loader-p9b-usb-bootstrap-ram.bin` to the Windows M-Flasher directory (the one containing m-flasher.exe). Keep its filename.
2. On the FAT32 stick, replace `LOADER/LOADER.BIN` with the matching new file from the same artifact. Keep original .fwsc files in `FIRMWARE`. Keep the existing BACK0001.BIN and any backups; P9B will generate another unused BACKnnnn.BIN and will never modify BEFORE.BIN. No PC-prepared backup is needed. Save musical data you care about with the firmware's own export/backup if available. Copy important USB contents to PC as a precaution. Keep at least 16 MiB free on the stick as practical headroom, not an enforced minimum. Each backup is 1 MiB; the first writer still requires a contiguous free cluster run of that size and a free end-of-directory entry. Total free space alone cannot guarantee those conditions. If allocation fails, copy important contents to a PC and use another FAT32 stick, or reformat only after backing everything up. Safely eject the stick.
3. Power on FM1, connect it to the PC, enter download mode in M-Flasher, close the GUI. Open PowerShell in the M-Flasher folder.
4. With FM1 still connected and in download mode, run:

   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-p9b-usb-bootstrap-ram.bin --addr 0x01C48000
   ```

5. Expect MASHINA BOOT P9B. Do not turn off FM1. Disconnect the PC cable, attach powered OTG + stick within 120 seconds, press and hold PLAY about one second, then release completely. The firmware browser should show MASHINA LOADER P9B and AUTO BACKUP - EXPERIMENTAL.
6. Select a trusted compatible firmware different from the one installed; briefly press and release PLAY once. It checks the FWSC, device and plan, creates a new numbered full raw backup (CREATING BACKUP, NO FM1 FLASH WRITES), flushes and verifies, reopens the file and revalidates the package. Do not unplug or power off during this process. If no changes are needed, pick a different firmware. Any backup error prevents NOR writes.
7. Expect BACKUP MATCH OK, target identity, PACKAGE TO WRITE, RESOURCE SECTORS, warnings, the precise numbered LOADER backup path, PLAY-to-install, OCT-back and timeout instructions. Note the path. Press and release either OCT button to return without flashing. Choose the same or another compatible changed package and briefly press/release PLAY again. Expect BACKUP MATCH OK with the **same backup filename**; no additional USB backup file should be generated in that session.
8. If the package and counts are correct and you accept the normal firmware-install risk, briefly press and release PLAY on BACKUP MATCH OK within 120 seconds. It displays CHECKING BACKUP and NO FM1 FLASH WRITES while comparing the reopened file against NOR once more. Only after success can INSTALLING start. Do not remove USB or interrupt power once starting.
9. Wait for INSTALL OK, package sectors written, VERIFIED SECTORS: 256, BOOT AND RESERVE UNCHANGED, FULL BYTE READBACK OK, and the backup path. If INSTALL STOPPED, do not boot normally or retry blindly; report exact screen. After INSTALL OK, detach OTG/stick, power cycle FM1, confirm the selected firmware works.
10. On PC, verify the numbered backup exists (1,048,576 bytes) and earlier backups remain. No comparison against a fresh PC backup is required for this test; that independent cross-check was done on P9A.

The backup is a raw whole-chip recovery image, not an application-specific .MSB. Standalone recovery and persistent bootloader installation were separate tests, since passed on the old-chip FM1 as documented in the Phase 10 record. The standard NOR write is non-atomic and an interruption may require PC or hardware recovery. Power/USB failure while publishing FAT metadata may leave orphan clusters. On any backup failure no NOR writes are authorized; check the stick on a PC before retrying.
