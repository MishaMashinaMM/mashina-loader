> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 3c — read-only physical target comparison

**RAM ONLY — no flash or eFuse write.** This is still not authorization to install. After P3a/P3b package checks, the probe reads the physical NOR's JEDEC capacity, physical eFuse key (or the documented final-page fallback), the existing boot head and chip-key config record, and the current encrypted app's first two headers. It checks that the package key matches the target, that 1 MiB geometry and the initial single-bank base/reserve match, and that the current app header decrypts in the same key. This does not certify the current app's full CRC or verify all future write ranges. Hardware test passed: package and device keys matched, JEDEC `856014`, and flash capacity 1,048,576 bytes. This confirms the read-only compatibility gate, not authorization to write.

1. Keep `LOADER/TEST.FWS` on the stick unchanged. Extract `mashina-loader-phase3c-RAM-ONLY` from a successful build, copy the bin next to M-Flasher and enter download mode.
2. Only run:
   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-phase3c-ram.bin --addr 0x01C30000
   ```
3. MASHINA LOADER P3C appears. **Within 120 seconds** unplug the PC, connect powered OTG with USB stick, then hold PLAY for a second. Wait for package/application checking and the device-read stage.
4. Expected `DEVICE MATCH OK`, package key and effective device key (normally both 980F), JEDEC ID, `FLASH BYTES: 1048576`, `BOOT HEAD AND KEY RECORD OK`. Report exact screen and reboot after unplugging the stick. If rejected or stuck, do not flash anything, power-cycle and note the result.
5. Before any persistent bootloader or firmware installation, obtain a verified full per-device backup with M-Flasher from download mode, **separate** from musical project backups. Use only read-only commands, e.g. `m-flasher info` / `m-flasher backup` (M-Flasher 0.13.0). Keep dumps private, labelled by physical unit; never send/dump unique device identity data unnecessarily.

The hardware driver uses SPI command 0x9F for JEDEC, 0x03 for raw reads, and the upstream documented two-byte 0xFF continuous-read exit. Only volatile eFuse read selectors are written. No program/erase/write-enable/status-write command or eFuse programming is present. All SPI/P33 polling loops are bounded. The RAM probe never returns to XIP; switch the unit off/on to restore hardware state. Geometry and key matches are necessary but not sufficient: firmware-family/layout-specific write policy, backup, recovery, and flash readback verification remain separate gates.
