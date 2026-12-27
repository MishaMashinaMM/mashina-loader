# MASHINA LOADER — one-time installation (experimental v0.1.0)

**Read this first.** MASHINA LOADER is a bootloader for the M-VAVE FM1, not a musical firmware. You install it once on FM1's boot area using a computer. After that, installing supported FWSC packages from powered USB OTG does not require M-Flasher or a computer. Normal power-on still starts your current musical firmware.

## What you need

- An FM1 with a charged battery, a working means of entering ROM download mode, and a direct USB data cable.
- A computer running M-Flasher. [M-Flasher v0.13.0](https://github.com/jvitkauskas/m-flasher/releases/tag/v0.13.0) on Windows was used for the physical tests.
- The MASHINA LOADER experimental package (not an old size report, RAM artifact, or recovery UF2).
- A powered USB OTG adapter and FAT32 USB stick. Keep at least 16 MiB free as practical headroom.
- A copy of the musical FWSC packages you want to install, saved locally. They are not included.

**Hardware:** old NOR `856014` physically passed. New NOR `B36014` is enabled in the standard installer but has not passed a physical test in this project. This is an experimental release candidate, not a guarantee for every FM1 or package. An initial bootloader write interrupted by power loss could require independent hardware recovery. Keep a full same-unit backup and do not start if you cannot enter download mode. XIAO is an independent recovery fallback, not a routine installation accessory.

## 1. Back up the FM1

1. Download/extract M-Flasher for your OS from the official releases. Connect only the intended FM1 directly to the computer, with no OTG stick or USB hub.
2. Put it in ROM download mode: if official m-bootloader is already installed, switch FM1 off, hold REC while switching it on, then release REC after startup. With the stock bootloader and a working compatible musical firmware, use M-Flasher's **DOWNLOAD MODE** button, or **CHOOSE ITS MIDI PORT** if M-Flasher does not recognize its MIDI name. Some firmwares have their own entry method; see [M-Flasher usage](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/docs/usage.md). A blank LCD is expected in ROM mode. If software cannot enter ROM, stop rather than attempting a blind write.
3. M-Flasher must identify **FM-1**, the installed bootloader and a supported flash chip; check the application and unit identity. Take **Back up the whole flash → Save full backup**; retain the 1 MiB BIN and accompanying JSON together on the computer, not just the stick. Keep any firmware-specific project/sample export separately. Before an experimental bootloader write, save a second full backup while FM1 is still in the same download-mode session and verify the BIN files match. Do not reuse another device's backup.

On Windows, for example, save both BIN/JSON pairs as `FM1-before-A` and `FM1-before-B` in the M-Flasher directory (the actual BIN names should be `FM1-before-A.bin` and `FM1-before-B.bin`). Open PowerShell in that directory as described below and run:

```powershell
(Get-Item .\FM1-before-A.bin).Length
(Get-Item .\FM1-before-B.bin).Length
(Get-FileHash .\FM1-before-A.bin).Hash -eq (Get-FileHash .\FM1-before-B.bin).Hash
```

Expected: `1048576`, `1048576`, `True`. Stop if the comparison fails. Keep both backups and matching JSON files.

## 2. Install the resident bootloader once

The physically verified transition is **stock → official m-bootloader 3.1 → MASHINA LOADER**. If official m-bootloader is already installed, skip the first write. A direct stock → MASHINA LOADER transition is expected to use the same upstream planner but has not yet been physically tested; use the verified route until that changes.

### Windows (tested)

1. Copy the file named `mashina-loader-p10-resident-EXPERIMENTAL.boot` from the package's `PC` folder into the folder containing `m-flasher.exe`. Do not copy it to the USB stick or rename it to FWSC. Verify its SHA-256 against the supplied SHA256SUMS.txt; use `Get-FileHash .\mashina-loader-p10-resident-EXPERIMENTAL.boot -Algorithm SHA256` when in the M-Flasher directory.
2. If the FM1 has the original stock bootloader, download [official **fm1-uboot.boot** v3.1](https://github.com/jvitkauskas/m-bootloader/releases/tag/v3.1) and copy that file into the same M-Flasher folder. Verify it using the upstream release checksum. Leave the FM1 connected and in download mode; close the M-Flasher GUI. Open File Explorer in the folder containing m-flasher.exe, type `powershell` in the Explorer address bar and press Enter to open PowerShell there.
3. **Stock starting point only:** run the following command. Verify the plan identifies FM-1, official bootloader 3.1-f71b87f and only the boot area 0x00000–0x03FFF (4 sectors / 16 KiB). Type `yes` only if correct. Wait for all sectors to be verified; if anything fails, do not power off or disconnect.

   ```powershell
   Start-Process -FilePath ".\m-flasher.exe" -ArgumentList "bootloader --file .\fm1-uboot.boot" -NoNewWindow -Wait
   ```

   On success, switch off FM1, disconnect USB, switch on normally, check your musical app, then switch off and reconnect the PC cable. Hold REC while switching on to re-enter download mode and release REC after startup. Check that official m-bootloader is recognized using `Start-Process -FilePath ".\m-flasher.exe" -ArgumentList "info" -NoNewWindow -Wait` in PowerShell. Retain the original stock backups; use the same backup procedure with two new filenames (e.g. `FM1-before-resident-A.bin` and `FM1-before-resident-B.bin`) for immediate recovery from the next write. Close the GUI before running CLI commands.
4. **With official m-bootloader installed and FM1 in download mode**, run:

   ```powershell
   Start-Process -FilePath ".\m-flasher.exe" -ArgumentList "bootloader --file .\mashina-loader-p10-resident-EXPERIMENTAL.boot" -NoNewWindow -Wait
   ```

   Verify that the proposed bootloader is `3.1-6e6aeaa-d-ml10` for FM-1, and that the only write is the 16 KiB boot area `0x00000–0x03FFF`. The chip key is kept. Do not use `--yes` or a raw flash/firmware command. Confirm by typing `yes` and press Enter once. Do not interrupt USB or power during the write. Wait for **Done: everything written is verified** and the FM1's **DONE - VERIFIED** screen.
5. Switch FM1 off, disconnect USB, and switch it on normally. Check the existing musical firmware. Then test cold REC (with normal PC data cable connected) and M-Flasher info to check `3.1-6e6aeaa-d-ml10 (fm1)`, app OK and the original identity. Switch off again, disconnect the cable, hold PLAY while switching on, release when the recovery menu appears. The menu should offer **USB STICK**, **BOOT APP**, **DOWNLOAD MODE**, **MIDI MODE**. Test BOOT APP. The version may be shown over the menu heading; the version and USB STICK entry distinguish the resident build.

The explicit Windows `Start-Process -NoNewWindow -Wait` invocation is used because the GUI-subsystem command can otherwise leave the PowerShell prompt active and fail to accept typed confirmation. If it is unresponsive, do not terminate a write or disconnect the unit; inspect the FM1 screen and seek support.

Other OSes: M-Flasher documents CLI `m-flasher bootloader --file PATH_TO_BOOT`, with corresponding CLI location for your OS. The FM1 hardware transition was tested via Windows; other desktop environments have not been separately tested here.

## 3. Prepare the USB stick

1. Copy important USB contents and backups to a computer first. Use FAT32 (formatting erases existing contents). Check free space.
2. Copy the **contents** of the package's `USB` folder to the USB stick's root (do not copy the containing USB folder). Confirm that `LOADER/LOADER.BIN` exists in that location.
3. Copy the compatible FM1 `.fwsc` files into `FIRMWARE`. Keep their original filenames. Never put the resident `.boot` file or a backup BIN in FIRMWARE. Existing numbered backups in LOADER must not be removed or overwritten.
4. Safely eject the stick. Follow [the user manual](USER_MANUAL.md) for routine standalone installations.

## If you have problems

If installation verification fails, keep power and data connection stable and consult the M-Flasher logs. Do not blindly retry or restart after a partial flash write. Normal boot, cold REC, and the upstream recovery menu are retained; the independent XIAO boot-only recovery procedure is a separate advanced fallback with strict same-unit backup checks, physically tested on the old chip only. See [recovery documentation](../recovery/README.md) and [hardware test record](TESTING_RESIDENT_BOOT.md) in the project repository. Do not use the XIAO recovery helper for normal firmware installation.

Project: https://github.com/MishaMashinaMM/mashina-loader
