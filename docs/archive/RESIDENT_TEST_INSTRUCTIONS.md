> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 10 resident MASHINA LOADER — controlled FM1 experiment

This is NOT a normal FWSC package or a public release. It contains the first flashable USB-resident derivative of upstream m-bootloader 3.1, pinned at 6e6aeaa62cda3bcb8dc6487d684b00c6f480379f (MIT). The boot screen reads MASHINA LOADER, the version ends in -ml10, and the menu replaces SD CARD with USB STICK. Normal boot, REC mask-ROM entry, BOOT APP and MIDI MODE remain upstream. The USB entry is always offered, even without a stick; choosing it runs the bounded read-only USB loader and validates an APP1 FM1 stage before calling it. Use only the supplied/trusted LOADER.BIN. CRC16 detects accidental corruption, not malicious code. The standard installer runs from RAM, with the same automatic backup and separate PLAY confirmation. No app or reserved sector is allocated to the resident loader.

## Before any write

- Only the specific backed-up test FM1 is authorized after reviewing the installation plan with the owner. Old chip physically tested with both upstream bootloaders and the RAM installer; new chip enabled in the standard installer but not physically tested.
- Retain the original stock backup pair, the ordinary m-bootloader release, the verified special boot-only XIAO recovery helper, and a charged unit. Leave another FM1 unchanged.
- Since the application changed in the P9B test, capture **two new verified identical 1 MiB same-unit images with the current official m-bootloader** before installing this candidate. These are the immediate recovery references, not the old MASHINA stock images. Keep the originals separately. Boot-only restoration refuses any non-boot mismatch; do not bypass it.
- Verify the artifact's SHA256SUMS. A normal M-Flasher bootloader --file installation must identify FM-1, preserve the device key and display only the four boot sectors 0x00000–0x03FFF. Do not write if any other range is proposed. Do not use the FWSC installer, restore, run-ram, or a raw flash writer with the .boot file. Do not use --yes. For Windows wait for the CLI with Start-Process -NoNewWindow -Wait before entering confirmation.
- During a write, do not interrupt power or USB. If any verification fails, leave the device in download mode and report it.

## Physical validation (each gate separately)

1. With USB stick disconnected, normal startup of the existing app. Cold REC enters ROM download and M-Flasher info verifies the resident version, board, key, app and flash chip. Capture a post-write dump and compare the non-boot bytes against the pre-write reference.
2. Cold PLAY with no stick: menu shows USB STICK, BOOT APP, DOWNLOAD MODE and MIDI MODE. Select USB STICK with a new PLAY press, after releasing the boot-entry press. USB LOAD ERROR is expected when no stick is attached; the menu should remain usable. Check BOOT APP and normal restart.
3. Cold PLAY with powered FAT32 OTG and a stick that lacks LOADER/LOADER.BIN: expect USB LOAD ERROR. With a deliberately invalid APP1 file, expect BAD LOADER.BIN (or a load rejection if bounds are invalid). Use a separate stick or temporarily rename the file on the PC, not while on FM1. No FM1 flash writes.
4. Cold PLAY with the matching supplied LOADER/LOADER.BIN and powered OTG attached: USB STICK then PLAY press/release should open the P9B firmware browser without M-Flasher. Do not select an install until that step is confirmed.
5. Select a trusted compatible changed FWSC from FIRMWARE. Verify fresh numbered backup, then confirm separately. INSTALL OK and normal target boot. Repeat cold USB entry with the new firmware. Keep the raw backups and verify boot/reserve preservation.

Recovery: if startup fails, first use cold REC ROM download. The independent XIAO boot-only recovery method was physically proven on old-chip FM1 by restoring the original stock bootloader from the verified pair; after any new app/data change the helper requires a matching non-boot reference. Do not deliberately damage the bootloader to test recovery.

The source commit and pinned upstream revision are included, along with baseline/candidate size metrics and checksums. Stage 0 code hash (excluding version bytes) must be identical to the upstream baseline, and the full candidate has to pass upstream RAM, compression, BANKCB and 16,112-byte payload checks. CI success is not physical validation.
