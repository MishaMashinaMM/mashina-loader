> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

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

## Physical test result

Phase 4a passed on the HYBRID test FM1: `DRY RUN OK`, 143 package sectors (127 different CRC32 fingerprints and 16 matching), four reset sectors (four nonblank), `HYBRID PROFILE MATCH`, `NO FLASH WRITES`. A full recovery backup was subsequently reported saved by M-Flasher 0.13.0 after a chip-side CRC32 match, with app OK and stock bootloader. P4b separately requires the exact full backup to match the physical flash before erasing.

## Pre-write backup gate (M-Flasher 0.13.0)

Use the **same physical FM1** and M-Flasher's download mode. Do not run an install, restore or bootloader command yet. From PowerShell in the M-Flasher folder:

```powershell
$dir = ".\FM1-HYBRID-before-loader"
New-Item -ItemType Directory -Force $dir | Out-Null
.\m-flasher.exe backup $dir
```

In [v0.13.0 source](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/src/ops.rs), the session reads the full flash and checks its CRC32 against the chip (or compares repeated reads when necessary); the backup snapshot writes a binary and JSON containing the SHA-256. Check the newly saved binary is exactly 1,048,576 bytes and the file SHA-256 equals the JSON's `sha256`.

```powershell
$b = Get-ChildItem $dir -Filter *.bin | Sort-Object LastWriteTime -Descending | Select-Object -First 1
$j = Get-Content ($b.FullName -replace '\.bin$','.json') -Raw | ConvertFrom-Json
$b.Length
(Get-FileHash $b.FullName -Algorithm SHA256).Hash -eq $j.sha256
```

Expected: 1048576, True. Keep both files private, with a second copy on separate storage. Back up musical data separately. Confirm ROM/download-mode access and normal boot before moving to any write-enabled test. Never substitute a dump from another unit.
