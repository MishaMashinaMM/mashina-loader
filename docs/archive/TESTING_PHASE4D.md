> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 4d — first actual HYBRID application installation (EXPERIMENTAL)

**This is NOT the read-only preflight or the one-sector restore test.** It really rewrites the musical firmware after a separate physical confirmation. Do not use as a general installer. P4c physical erase/restore, exact entire-flash readback and normal HYBRID reboot passed. Independent USB_KEY recovery is **not** verified on the stock-bootloader test unit. If the owner chooses to proceed without that check, a failure/power interruption can leave FM1 unable to boot or enter download mode via the musical app; app-independent hardware recovery may then be necessary despite the backup. No automatic rollback. Use only the same backed-up physical FM1, and keep the other units unchanged. Do not proceed if unwilling to accept that risk.

The stock boot head [0,0x4000) and unit-specific reserve [0xFF000,0x100000) are never in the allowed write ranges. Only the HYBRID profile of both package and installed app and JEDEC 856014 are accepted. App range [0x4000,0x93000), four 4 KiB reset sectors at 0xD6000, 0xD7000, 0xFC000 and 0xFD000. This is a destructive clean install; export needed musical data separately. No bootloader substitution, general third-party compatibility or OTA-record cleanup in this phase.

## Preparation

1. Power-cycle normally and ensure HYBRID works. Keep the original stock full backup private. Enter PC download mode and make a fresh full backup after the normal boot:
   ```powershell
   .\m-flasher.exe backup .\FM1-HYBRID-before-P4D
   ```
   Verify M-Flasher's chip-side CRC match and a 1,048,576-byte .bin, with its .json. Keep the full originals safe on the PC. Do not reboot into the app again before testing.
2. Use the same FAT32 stick and known HYBRID file as in all previous tests: `LOADER/TEST.FWS`. Replace the USB copy `LOADER/BEFORE.BIN` with a renamed copy of the newly verified full .bin from this same device. Retain the original .bin/.json on PC.
3. Download, extract the successful Actions artifact `mashina-loader-phase4d-HYBRID-EXPERIMENTAL-WRITES`. Copy `mashina-loader-phase4d-hybrid-install-ram.bin` to the M-Flasher directory.
4. With FM1 in PC download mode, run from PowerShell:
   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-phase4d-hybrid-install-ram.bin --addr 0x01C30000
   ```
5. When MASHINA LOADER P4D appears, keep FM1 on, disconnect PC USB, attach powered OTG/stick, hold PLAY for one second within 120 seconds. This is preflight only.
6. Wait until BACKUP MATCH OK, APP TO WRITE, RESET TO ERASE, CLEAN INSTALL - LOSES DATA. Check expected counts (127, 4 in previous preflight; may vary). If rejected or uncertain, stop/power-cycle before confirmation. Only if accepting the experimental recovery/data-loss risk, release PLAY and hold again two seconds within the second 120-second limit. From then until final result do not unplug stick, power-cycle or press other buttons.
7. Expect INSTALL OK, APP WRITTEN, RESET ERASED, VERIFIED SECTORS: 256, BOOT AND RESERVE UNCHANGED, FULL BYTE READBACK OK. Report exact screen before reboot. The installer writes changed app body sectors, erases the four clean-install reset sectors if nonblank, writes app header sector last if changed, checks every erased/programmed sector and finally every byte of flash against package/backup/erased reset expectations. Package bytes are rechecked against preflight CRC32 and SHA-256; each target's original contents are also checked before erase. This is not an atomic install.
8. When INSTALL OK is displayed, power off, disconnect OTG/stick, power on normally; report the firmware version/ABOUT and basic audio, keys, knobs, MIDI.

If INSTALL STOPPED appears after write confirmation, keep power stable until the terminal error screen, report exact reason/sector. The application may not be bootable; do not assume app-based PC download mode is available. Do not try further experimental writes. Preserve the full same-unit backup for recovery.

## Physical hardware result — PASS

Photos confirm BACKUP MATCH OK, APP TO WRITE: 127, RESET TO ERASE: 4, INSTALLING, VERIFYING ALL 256 SECTORS, and final INSTALL OK, APP WRITTEN: 127, RESET ERASED: 4, VERIFIED SECTORS: 256, BOOT AND RESERVE UNCHANGED, FULL BYTE READBACK OK. The user reported that HYBRID started normally after power cycle and played factory sounds instead of the former user sounds, as intended for the clean-install policy. This is the first full USB application installation on the physical FM1 with the stock bootloader. This does not establish other firmware-family compatibility, interrupted-write recovery, or a persistent bootloader install. The original pre-install full recovery backup remains private.
