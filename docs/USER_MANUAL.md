# MASHINA LOADER — user manual

MASHINA LOADER lets you change the musical firmware on your FM1 using a USB stick. If you have not installed MASHINA LOADER yet, first follow the [one-time installation guide](INSTALLATION.md).

**[Watch the installation and usage video tutorial on YouTube](https://www.youtube.com/watch?v=G4acHcpsaVQ)**

## Prepare your USB stick

1. Use a FAT32 USB stick with at least 16 MiB of free space recommended.
2. Extract the MASHINA LOADER download. Copy the **contents** of its USB folder to the root of your stick.
3. Copy your FM1 firmware files into the FIRMWARE folder. Keep their original `.fwsc` filenames.

For example, the stick should look like this:

```
LOADER/
    LOADER.BIN
FIRMWARE/
    mashina.fwsc
    sampler.fwsc
    hybrid.fwsc
```

You can keep other files on the stick. Use the LOADER.BIN supplied by MASHINA LOADER, and safely eject the stick from your computer.

## Install a firmware

1. Switch FM1 off.
2. Connect the powered OTG adapter and the prepared USB stick to FM1.
3. Press and hold PLAY while switching FM1 on. Release PLAY when the menu appears.
4. Select **USB STICK**. Briefly press and release PLAY.
5. Browse the list by turning SELECT, or by pressing OCT− / OCT+.
6. Highlight the firmware you want. Briefly press and release PLAY once to select it.
7. Wait for **BACKUP MATCH OK**. Your current FM1 has been backed up to the USB stick. Nothing has been installed yet.
8. Check that the correct firmware is selected. To install it, briefly press and release PLAY again. To choose a different firmware, press OCT− or OCT+. If you do not confirm within 120 seconds, the loader returns to the firmware list automatically.
9. Wait until **INSTALL OK** appears. **Do not switch off FM1 or disconnect the USB stick or OTG power while installation is in progress.**
10. Switch FM1 off. Disconnect the OTG adapter and switch FM1 on normally. Your new firmware starts.

To change firmware again, repeat these steps. There is no need to reinstall MASHINA LOADER or connect a computer.

## Backups

MASHINA LOADER automatically saves a full backup of your FM1 in the LOADER folder before making changes. Backups have numbered filenames such as BACK0001.BIN. Each takes 1 MiB.

Keep important backups on a computer as well as the USB stick. Old backups are not automatically deleted. If the USB stick has insufficient usable space, try another FAT32 stick or back up its contents and reformat it before trying again.

A full backup is not the same as a firmware-specific project backup. Changing firmware can overwrite or reset your projects, presets and samples. Export anything important from the current firmware before changing it. Full BIN backups can be restored using a computer and M-Flasher; this version does not restore them from a USB stick.

## Start your FM1

| What you want to do | How |
|---|---|
| Use the installed firmware | Switch FM1 on normally. |
| Open MASHINA LOADER | Hold PLAY while switching on; release when the menu appears, select USB STICK. |
| Start the firmware from the menu | Choose BOOT APP. |
| Enter download mode for use with a computer | With FM1 off, connect a USB data cable to the computer. Hold REC while switching FM1 on, then release after about two seconds. Alternatively open the PLAY menu and select DOWNLOAD MODE. |
| Enter MIDI mode | Open the PLAY menu and select MIDI MODE. |

## Troubleshooting

| Message or problem | What to do |
|---|---|
| USB LOAD ERROR | Check the powered OTG adapter, FAT32 stick and LOADER/LOADER.BIN path. |
| BAD LOADER.BIN | Replace LOADER.BIN with the file from the official MASHINA LOADER download. |
| No firmware files | Check that your original .fwsc files are in FIRMWARE at the root of the stick. |
| Backup could not be created | Make more usable free space or try another FAT32 stick. Do not bypass the backup. |
| Package rejected | Check that it is an FM1 firmware package compatible with your unit and flash chip. |
| Installation fails or stops | Leave FM1 powered on and connected. Note the exact message and seek help before restarting or attempting another write. |

## Supported devices

Old-chip FM1 (`856014`) has been hardware-tested. New-chip FM1 (`B36014`) support is enabled but has not yet been hardware-tested. Always use firmware intended for your FM1 hardware.

See [installation and bootloader replacement](INSTALLATION.md) if you want to return to another bootloader.
