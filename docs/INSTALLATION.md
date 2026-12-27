# MASHINA LOADER — installation guide

You only need to install MASHINA LOADER once. Afterward, you can switch between compatible FM1 firmware files directly from a USB stick. Your existing firmware will still start normally.

You can install directly over either the factory bootloader or official m-bootloader.

**[Watch the installation and usage video tutorial on YouTube](https://www.youtube.com/watch?v=G4acHcpsaVQ)**

## Before you start

- Download [MASHINA LOADER v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/releases/tag/v0.1.0) and extract `MASHINA-LOADER-v0.1.0.zip`.
- Download and extract [M-Flasher v0.13.0](https://github.com/jvitkauskas/m-flasher/releases/tag/v0.13.0) for your computer.
- Charge your FM1 and use a reliable USB data cable. You also need a powered USB OTG adapter and a FAT32 USB stick for everyday use.
- Old-chip FM1 (`856014`) is hardware-tested. New-chip FM1 (`B36014`) support is enabled but not yet hardware-tested.
- Export important musical projects and save a full backup of your own unit. M-Flasher automatically backs up the FM1 before the bootloader write, but a separate copy is recommended.

Interrupting a bootloader write can make hardware recovery necessary. Keep power and USB connected throughout the write.

## 1. Enter download mode

Connect the FM1 directly to the computer using a USB data cable. Do not connect the OTG adapter yet.

- **Factory bootloader:** start FM1 normally and open M-Flasher. Use DOWNLOAD MODE (or CHOOSE ITS MIDI PORT if it does not recognize your firmware). If your firmware needs a different method, follow [M-Flasher's instructions](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md).
- **Official m-bootloader or MASHINA LOADER:** switch FM1 off, keeping the USB data cable connected. Hold REC while switching FM1 on. Release REC after about two seconds. A blank screen is normal until M-Flasher connects. Alternatively hold PLAY while switching on, release when the menu appears, then choose DOWNLOAD MODE.

Make sure M-Flasher recognizes the correct FM-1 and its flash chip. If it cannot find the unit in download mode, stop.

If you want to make an additional backup, use M-Flasher's full backup option now. Keep the file on your computer and do not use another FM1's backup.

## 2. Install MASHINA LOADER (Windows)

1. In the extracted MASHINA LOADER package, open the PC folder. Copy **MASHINA-LOADER.boot** to the folder containing `m-flasher.exe`.
2. Leave FM1 connected and in download mode. Close the M-Flasher GUI.
3. Open the folder containing `m-flasher.exe` in File Explorer, type `powershell` in the address bar, and press Enter.
4. In the PowerShell window that opens, check the file's checksum:

   ```powershell
   Get-FileHash .\MASHINA-LOADER.boot -Algorithm SHA256
   ```

   Compare the hash with the one in the download's SHA256SUMS.txt. If it does not match, stop and download the file again.
5. In the same PowerShell window, run:

   ```powershell
   Start-Process -FilePath ".\m-flasher.exe" -ArgumentList "bootloader --file .\MASHINA-LOADER.boot" -NoNewWindow -Wait
   ```

6. Check the installation prompt: it must identify FM-1 and show that only the bootloader (4 sectors, 16 KiB) will be written. If correct, type `yes` and press Enter.
7. **Do not unplug FM1 or switch it off until M-Flasher reports Done: everything written is verified.** FM1 should display DONE - VERIFIED. Retain the automatic recovery backup saved by M-Flasher (normally in Documents/M-Flasher/backups on Windows).
8. Switch FM1 off, disconnect the USB cable and switch FM1 on normally. Your existing musical firmware should start.

If you encounter an error during writing, keep the FM1 powered and connected and seek help before restarting.

On other operating systems, see the [M-Flasher command-line instructions](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md) for using `m-flasher bootloader --file PATH_TO_BOOT`.

## 3. Prepare a USB stick

1. Use a FAT32 USB stick with at least 16 MiB of free space recommended. Back up its existing contents before reformatting it, if necessary.
2. Copy the **contents** of the extracted package's USB folder to the root of the stick. You should have LOADER/LOADER.BIN and a FIRMWARE folder.
3. Copy the original .fwsc files you want to install into FIRMWARE. Do not rename them.
4. Safely eject the stick. Follow the [user manual](USER_MANUAL.md) to install your first firmware from USB.

If MASHINA LOADER is already installed, you can update LOADER.BIN on the stick without reinstalling the bootloader unless a future release specifically requires it.

## Remove or replace MASHINA LOADER

You can use M-Flasher again to replace MASHINA LOADER with a compatible FM1 bootloader:

- **Official m-bootloader:** download the appropriate `fm1-uboot.boot` from [m-bootloader releases](https://github.com/jvitkauskas/m-bootloader/releases). Follow steps 1 and 2 above to enter download mode and run the bootloader command, using that filename instead.
- **Factory bootloader:** follow [M-Flasher's stock bootloader instructions](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md) with an appropriate official FM1 firmware package. Restoring a complete BIN backup is different: it also replaces the musical firmware and stored data.

When another bootloader replaces MASHINA LOADER, the standalone USB-loading menu is removed. If you need help with recovery, see [advanced recovery documentation](../recovery/README.md) or open an issue on the [project's GitHub repository](https://github.com/MishaMashinaMM/mashina-loader/issues).
