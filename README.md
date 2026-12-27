# MASHINA LOADER

**Change the firmware on your M-VAVE FM1 directly from a USB stick — without a computer.**

Install MASHINA LOADER once, then choose from compatible FM1 `.fwsc` files on your USB stick whenever you want to switch firmware. Your FM1 still starts its currently installed firmware normally. MASHINA LOADER works independently of the musical firmware and is not restricted to the MASHINA firmware family.

**[Watch the installation and usage video tutorial on YouTube](https://www.youtube.com/watch?v=G4acHcpsaVQ)**

## Download

**[MASHINA LOADER v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/releases/tag/v0.1.0)**

Download `MASHINA-LOADER-v0.1.0.zip` from the release's Assets section.

## What you need

- M-VAVE FM1.
- A powered USB OTG adapter and a FAT32 USB stick.
- Compatible FM1 `.fwsc` files.
- A computer and [M-Flasher](https://github.com/jvitkauskas/m-flasher) for the one-time installation only.

## Install once

Follow the **[step-by-step installation guide](docs/INSTALLATION.md)**. You can install MASHINA LOADER directly over the factory bootloader or m-bootloader. No intermediate bootloader is needed. Keep a backup of your FM1 before installation.

## Switch firmware

1. Copy the contents of the download's `USB` folder to the root of your FAT32 stick. Copy your original `.fwsc` files into the `FIRMWARE` folder.
2. With FM1 switched off, connect the powered OTG adapter and USB stick.
3. Hold PLAY while switching FM1 on; release PLAY when the menu appears.
4. Select **USB STICK** and press and release PLAY.
5. Browse the firmware list with SELECT or OCT− / OCT+. Press and release PLAY to select a firmware.
6. When **BACKUP MATCH OK** appears, press and release PLAY again to install, or press an OCT button to go back.
7. After **INSTALL OK**, switch FM1 off, disconnect the OTG adapter and switch FM1 on normally.

The loader automatically saves a numbered full backup before installation. Keep sufficient free space on the USB stick (at least 16 MiB recommended). Firmware changes can overwrite presets, projects and samples; export anything important separately.

**[Read the user manual](docs/USER_MANUAL.md)** for the complete USB procedure, backup instructions and troubleshooting.

## Compatibility

- Factory bootloader and official m-bootloader: direct one-time installation supported.
- FM1 with the old flash chip (`856014`): hardware-tested.
- FM1 with the new flash chip (`B36014`): support enabled, but not yet hardware-tested.
- Compatible FM1 FWSC packages from MASHINA and other developers. Unsupported packages are rejected; not every possible FM1 package is guaranteed to work.

## Credits and source

MASHINA LOADER builds on [m-bootloader](https://github.com/jvitkauskas/m-bootloader) and [M-Flasher](https://github.com/jvitkauskas/m-flasher) by jvitkauskas. The project source is GPL-3.0-only; upstream m-bootloader is MIT-licensed. See the release for corresponding source and licenses.

[Development and technical reference](docs/DEVELOPMENT.md)
