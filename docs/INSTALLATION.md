# MASHINA LOADER v0.1.0 — one-time installation

MASHINA LOADER replaces only the bootloader on M-VAVE FM1. After this one-time computer installation, compatible .fwsc firmware packages can be installed from a powered USB stick without a computer. Normal power-on still starts your existing firmware.

**Direct installation from either the original M-VAVE stock bootloader or official m-bootloader has passed on old-chip FM1 hardware. No intermediate bootloader is required.**

## What you need

- M-VAVE FM1, charged battery, direct USB data cable and working ROM download mode.
- [M-Flasher v0.13.0](https://github.com/jvitkauskas/m-flasher/releases/tag/v0.13.0) (Windows tested).
- Extracted MASHINA-LOADER-v0.1.0.zip, containing PC/MASHINA-LOADER.boot and USB/LOADER/LOADER.BIN.
- Powered USB OTG adapter and FAT32 USB stick, with at least 16 MiB free as practical headroom.
- Compatible FM1 .fwsc firmware files of your choice (not included).

Old NOR chip 856014 passed physical testing on two units. New NOR B36014 support is enabled in the standard installer but remains physically untested. A failed initial bootloader write could require independent hardware recovery. Do not proceed if you have no working download mode, or cannot keep power and USB stable. Back up anything valuable before flashing.

## 1. Enter download mode

1. Download and extract M-Flasher for your computer. Connect only the intended FM1 directly to the PC using its USB data cable, without an OTG adapter or hub.
2. With the stock bootloader and a compatible running musical firmware, use M-Flasher's DOWNLOAD MODE button (or CHOOSE ITS MIDI PORT if needed). With official m-bootloader or MASHINA LOADER already installed: switch FM1 off, keep the PC cable connected, hold REC, switch FM1 on and release REC after about two seconds. A blank display is normal before M-Flasher takes over. If cold REC does not work, hold PLAY at power-on to enter the recovery menu, release PLAY and select DOWNLOAD MODE. For other firmware-specific methods, see [M-Flasher's instructions](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md). Stop if the device is not recognized.
3. Confirm M-Flasher identifies the correct FM-1, its flash chip, app status and unit identity.
4. Recommended precaution: use Back up the whole flash / Save full backup in M-Flasher and retain the full same-unit BIN and associated JSON off the USB stick. Export important musical projects separately. M-Flasher also makes an automatic full backup before the bootloader write. The extra manual backup and the two-dump comparison used during development are not prerequisites for installation.

## 2. Install MASHINA LOADER directly (Windows)

1. Copy **MASHINA-LOADER.boot** from the release ZIP's PC folder into the folder containing m-flasher.exe.
2. Leave FM1 connected and in download mode. Close the M-Flasher GUI. Open that folder in File Explorer, type `powershell` in its address bar and press Enter. This opens PowerShell in the correct directory.
3. Verify the downloaded file against the release ZIP's SHA256SUMS.txt:

   ```powershell
   Get-FileHash .\MASHINA-LOADER.boot -Algorithm SHA256
   ```

   Compare the complete SHA-256, ignoring letter case. Stop if different.
4. In the same PowerShell window, run:

   ```powershell
   Start-Process -FilePath ".\m-flasher.exe" -ArgumentList "bootloader --file .\MASHINA-LOADER.boot" -NoNewWindow -Wait
   ```

5. Confirm the plan identifies FM-1, the new bootloader version 3.1-6e6aeaa-d-ml10, and **only** the four boot sectors 0x00000–0x03FFF (16 KiB). The unit's chip key is kept. If correct, type `yes` and press Enter. Do not unplug or power off during writing. M-Flasher saves a recovery backup (on Windows, normally Documents/M-Flasher/backups); retain the exact backup for this unit.
6. Wait for **Done: everything written is verified** and the FM1's DONE - VERIFIED screen. If an error occurs during writing, leave power and the connection stable and seek recovery advice; do not blindly restart.
7. Switch FM1 off, disconnect the computer USB cable, and switch it on normally. Check that your existing musical firmware starts. That is the entire one-time bootloader installation.

The same command is used for either starting bootloader. If MASHINA LOADER is already installed at this version, do not rewrite the bootloader merely to update LOADER.BIN. On Windows, use the explicit Start-Process invocation to ensure the command receives typed confirmation. Other OSes: follow M-Flasher's documented command-line invocation, `m-flasher bootloader --file PATH_TO_BOOT`; those desktop environments were not separately hardware-tested here.

## 3. Prepare the USB stick

1. Back up the contents of the stick first. Use FAT32 (formatting erases existing contents). Check free space.
2. Copy the **contents** of the release ZIP's USB folder to the stick's root, not the enclosing USB folder. The stick must contain LOADER/LOADER.BIN and FIRMWARE/.
3. Copy any compatible FM1 .fwsc files into FIRMWARE, keeping their original filenames. Do not put the .boot file or a backup BIN in FIRMWARE. Retain existing numbered LOADER backups.
4. Safely eject the stick. Follow the [everyday USB installation instructions](USER_MANUAL.md).

## Removing or replacing MASHINA LOADER

MASHINA LOADER retains ROM download mode. It does not prevent another compatible FM1 bootloader from being installed. For example, to install [official m-bootloader](https://github.com/jvitkauskas/m-bootloader/releases), use M-Flasher's same bootloader command with the official downloaded fm1-uboot.boot file (copy into the M-Flasher folder first). Enter download mode with the PC data cable connected before switching on; close the GUI and confirm only the four boot sectors are written. To return to stock, consult [M-Flasher's documented stock bootloader extraction command](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md) with the appropriate official FM1 firmware package. A full raw flash restoration also replaces application and user data, so do not confuse that with a bootloader-only replacement. The MASHINA LOADER menu will disappear once the resident bootloader is replaced.

The upstream boot replacement mechanism and independent stock recovery were tested on old hardware; replacing this resident derivative through M-Flasher with each other bootloader has not been separately physically tested. An independent XIAO boot-only recovery path was tested from official m-bootloader to stock; it requires matched same-unit backups and has strict preflight conditions. XIAO is not needed in normal use. See [recovery documentation](../recovery/README.md) and [hardware test record](TESTING_RESIDENT_BOOT.md).

Project: https://github.com/MishaMashinaMM/mashina-loader
