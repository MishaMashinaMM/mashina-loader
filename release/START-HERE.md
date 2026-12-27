# MASHINA LOADER v0.1.0

Install compatible FM1 firmware directly from USB. Old-chip FM1 tests passed on two units, with either original stock or official m-bootloader as the starting point. New-chip support is enabled but awaits physical testing.

## Install once using your computer

Read **[docs/INSTALLATION.md](docs/INSTALLATION.md)** first. One bootloader operation with M-Flasher installs MASHINA LOADER directly from stock or official m-bootloader. No intermediate bootloader installation is required. Keep a full same-unit recovery backup; M-Flasher automatically saves one before writing.

- PC/MASHINA-LOADER.boot is the bootloader file (not a FWSC).
- USB/ contains the USB installer and a folder for your own firmware files.

## Use without a computer after setup

Copy the contents of USB/ to the root of a FAT32 stick, add original .fwsc files to FIRMWARE, and keep space for backups. Connect powered OTG while FM1 is off, hold PLAY while switching on, release when the menu appears, select USB STICK and browse the firmware files. One brief PLAY press selects and verifies the firmware and creates a backup; a second separate brief PLAY press confirms the install.

Read **[docs/USER_MANUAL.md](docs/USER_MANUAL.md)** for exact steps, timeout, cancel and backup behavior. See [release notes](docs/RELEASE_NOTES.md) for hardware and package compatibility limitations. No firmware packages or computer flasher executables are included. XIAO is an emergency fallback only, not part of normal installation.

Project: https://github.com/MishaMashinaMM/mashina-loader
