# MASHINA LOADER v0.1.0

## Install once using your computer

Follow **[docs/INSTALLATION.md](docs/INSTALLATION.md)**. You can install MASHINA LOADER directly over the factory bootloader or official m-bootloader, with no intermediate step.

- PC/MASHINA-LOADER.boot is the bootloader file for M-Flasher.
- USB/ contains the USB installer and a folder for your firmware files.

## Switch firmware without a computer

Copy the contents of USB/ to a FAT32 USB stick, add your .fwsc files to FIRMWARE, and keep at least 16 MiB free. With FM1 off, connect powered OTG, hold PLAY while switching on, then release when the menu appears. Select USB STICK and browse the firmware files. One brief PLAY press checks the selected firmware and backs up your FM1; a second brief PLAY press confirms installation.

**[docs/USER_MANUAL.md](docs/USER_MANUAL.md)** explains the procedure, backup and troubleshooting.

Old-chip FM1 (856014) has been hardware-tested. New-chip FM1 (B36014) support is enabled but has not yet been hardware-tested. Firmware files and M-Flasher are not included.

Project: https://github.com/MishaMashinaMM/mashina-loader
