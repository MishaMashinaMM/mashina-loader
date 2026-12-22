# Phase 4a — read-only installation dry run

**RAM ONLY — no flash or eFuse writes.** P3c passed on physical FM1: package and effective device keys matched; JEDEC `856014` and capacity 1,048,576 bytes. P4a builds an initial same-family HYBRID plan only. It validates the package and the current boot/key and requires exact matching 32-byte encrypted-layout tags for package and target. No source package updater is executed.

Planned ranges derived from the existing HYBRID updater (mashina-hybrid commit 298ed5f6ebe5749d0d563409851d89b84bd987e1):

- Application/package data: [0x4000, 0x93000), 143 x 4 KiB sectors.
- Destructive clean-install reset: 0xD6000, 0xD7000, 0xFC000, 0xFD000 (four individual 4 KiB sectors).
- Everything else outside the proposed ranges, including boot head [0, 0x4000) and unit-specific final reserve [0xFF000, 0x100000), is excluded. This is not a full user-data wipe. OTA-record handling and recovery are separate future gates.

The package flash CRC is rechecked while collecting raw CRC32 fingerprints. USB is shut down before SPI reads. CRC32 comparisons are diagnostics only, not proof of byte equality, authenticity or write authorization. A future writer must verify actual source and readback bytes.

1. Keep the same HYBRID package at `LOADER/TEST.FWS`. Extract `mashina-loader-phase4a-RAM-ONLY` from a successful Actions build.
2. Copy the bin next to M-Flasher, enter download mode, and run:
   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-phase4a-ram.bin --addr 0x01C30000
   ```
3. Within **120 seconds** after MASHINA LOADER P4A appears, unplug PC USB, connect powered OTG + stick, and hold PLAY for a second.
4. Wait for `DRY RUN OK`, `APP SECTORS: 143`, `CHANGE`, `UNCHANGED` (sum = 143), `RESET SECTORS: 4`, `NONBLANK RESET` (0–4), `HYBRID PROFILE MATCH`, `NO FLASH WRITES`. Counts depend on the installed image and user data. Report them. If rejected or stuck, power-cycle and report the exact message.
5. Unplug OTG/stick and power-cycle. Confirm original firmware still works.

Before the first write, save a private, verified full per-device flash backup with M-Flasher in download mode, and separately save musical data via Web Library or USB. Keep another FM1 unchanged. ROM recovery, write protection boundaries and safe interrupted-write handling must be established before any persistent bootloader or firmware installation.
