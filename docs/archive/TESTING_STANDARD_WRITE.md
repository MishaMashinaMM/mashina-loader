> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 8 — first actual standard application install (experimental)

**Physical result (2026-12-22, build 8ba3ead):** Owner reported INSTALL OK and successful MASHINA SAMPLER boot and operation after restart. This established generic P8 writing on an old-chip FM1 with the original stock bootloader. The revised P8 build changes the confirmation and return-to-browser navigation; it does not change the sector planner or writer. The owner reported all navigation checks and normal restart passed on 2026-12-27 (build 3af9dc7). If repeating for confirmation UI testing, choose a trusted compatible package. This is not a new per-firmware install profile. Do not modify the bootloader. The independent hardware recovery path has not been validated; writes are non-atomic, and an interruption can leave the application unbootable. Save both a fresh exact recovery image and any musical data you wish to preserve. If you are unwilling to accept the risk, stop at the confirmation screen before the second PLAY press/release.

## Procedure (old-chip stock-bootloader FM1)

1. If still at DRY RUN OK, turn FM1 off, detach OTG/stick, power on normally and confirm that the original musical firmware starts. With stable power, prepare the same FAT32 USB stick.
2. Use the two matching files from the latest successful [Phase 8 build](https://github.com/MishaMashinaMM/mashina-loader/actions): `mashina-loader-usb-bootstrap-ram.bin` in the M-Flasher PC directory, and `LOADER/LOADER.BIN` on the USB stick. Keep the desired trusted original .fwsc in `FIRMWARE/`. For a meaningful write test, choose a known working firmware different from the currently installed one. Remove duplicate test copies if convenient. Do not rename .fwsc files.
3. Connect the same FM1 to the PC, open M-Flasher and enter download mode, then close the GUI once download mode is established. In PowerShell in the M-Flasher folder run:

   ```powershell
   .\m-flasher.exe backup .\FM1-P8-before-write
   ```

   Wait for 100% read/CRC verification and the Backup saved path. Keep the original backup and its accompanying metadata (if present) on the PC. The .bin must be exactly 1,048,576 bytes. Do not power-cycle or use the musical firmware after making this backup.
4. Copy the freshly saved **.bin** file from the exact Backup saved path into the stick's `LOADER` folder and rename **only the copy** `BEFORE.BIN`, not `BEFORE.BIN.bin`. Replace any stale BEFORE.BIN. Preserve the original on PC. Check that LOADER contains matching LOADER.BIN and fresh BEFORE.BIN. Safely eject the stick.
5. With the same FM1 still in download mode and PC USB connected, run:

   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-usb-bootstrap-ram.bin --addr 0x01C48000
   ```

6. Wait for MASHINA BOOT P8. Without powering off, disconnect PC data cable, attach powered OTG/stick within 120 seconds, press and hold PLAY for approximately one second and release completely.
7. Wait for SELECT FIRMWARE. Highlight the trusted desired file, briefly press PLAY once and release completely. Let validation and backup comparison finish.
8. Expect BACKUP MATCH OK, target package identity, PACKAGE TO WRITE and RESOURCE SECTORS, and the separate PRESS AND RELEASE PLAY TO INSTALL prompt (older P8 artifacts instead require a two-second hold). If there is a mismatch, rejected package, zero changed sectors, or unexpected message, stop and report it. No flash writes have been authorized yet. If the package and nonzero change count are correct and you accept the risk, briefly press PLAY once and release it completely. This is the second distinct PLAY press, after the initial selection; it starts INSTALLING without a long hold. Alternatively, press and release either OCT button, or wait 120 seconds, to return to the firmware list without writing. The same file remains highlighted. The list has no idle timeout; select again for fresh package and backup verification. The original BEFORE.BIN can be reused only if it still matches the current device byte-for-byte. Do not disconnect the stick, switch off or interrupt power while installing.
9. Wait until INSTALL OK, PACKAGE WRITTEN, NO EXTRA ERASES, VERIFIED SECTORS: 256, BOOT AND RESERVE UNCHANGED and FULL BYTE READBACK OK. If the installer reports INSTALL STOPPED or any other failure after writing, stop and report the exact screen; do not attempt normal boot or retry blindly.
10. After INSTALL OK, remove OTG/stick, power FM1 off then on. Verify the selected firmware boots and basic functionality works. Report the final screen and boot result. The original bootloader should remain byte-identical. The package may replace data, and the newly installed app may initialize its own storage; universal installation does not promise preservation of incompatible musical data.

This is a temporary PC-started RAM test with a fresh external backup. Future standalone use will create or manage its safety backup directly from the stick; persistent USB boot and recovery must be developed and verified separately.
