# MASHINA LOADER v0.1.0-experimental

**This is experimental.** The old-chip FM1 hardware test passed. New-chip standard write support is enabled but physical testing is still outstanding.

## Install once using your computer

Read **[docs/INSTALLATION.md](docs/INSTALLATION.md)** first. Back up the entire FM1. The tested initial path uses official m-bootloader 3.1 if you have the stock bootloader, then installs the MASHINA LOADER .boot file with M-Flasher. If you already have official m-bootloader, only the resident installation is needed.

- PC/ contains the bootloader file (this is NOT a FWSC).
- USB/ contains the second-stage loader and a folder for your own FWSC files.

## Use after one-time setup

Copy the contents of USB/ to the root of a FAT32 stick, add your FWSC files to FIRMWARE, and keep space for backups. Connect powered OTG and hold PLAY while switching on. Release PLAY, choose USB STICK and select the firmware. One brief PLAY press checks it and creates a backup; a second brief PLAY press confirms the install.

Read **[docs/USER_MANUAL.md](docs/USER_MANUAL.md)** for all instructions, including timeout, cancel and backup behavior.

See [release notes](docs/RELEASE_NOTES.md) for compatibility and testing limits. No firmware packages or computer flasher executables are included. XIAO is an emergency fallback only, not part of normal installation.

Project and source: https://github.com/MishaMashinaMM/mashina-loader
