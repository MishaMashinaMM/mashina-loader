> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 2 — USB stage bootstrap hardware test (RAM ONLY)

**Do not flash either of these files.** This test harness uses the USB bootstrap source from the size-tested resident candidate, but is not that bootloader. The harness checks the entire 32 KiB companion image byte for byte, including its FM1 stage-2 trailer, before calling the harmless fixture. No flash programming is included.

1. Extract the successful `mashina-loader-phase2-RAM-ONLY` Actions artifact. Keep both test files from the same artifact. Copy the `LOADER` folder onto the root of a FAT32 stick so `LOADER/LOADER.BIN` exists (32,768 bytes). This is only the known test fixture, not a firmware package.
2. With the USB stick disconnected, enter FM1 Download mode using M-Flasher as for Phase 1. Do not install a bootloader or use a flash/restore command.
3. From the extracted artifact directory, use M-Flasher's CLI (substitute the actual executable path if necessary):
   ```powershell
   m-flasher run-ram .\mashina-loader-phase2-ram.bin --addr 0x01C30000
   ```
   Do not add `--call` or `--read`. A non-returning jump warning is expected. Confirm the screen reads MASHINA LOADER P2.
4. **You have 120 seconds from the displayed prompt.** Disconnect the PC cable, connect the powered OTG adapter and USB stick, release PLAY if already pressed, then hold PLAY for a second. Never connect the PC and powered host cable simultaneously. If cancelled, power-cycle and repeat.
5. Expected `USB STAGE2 OK` / `32768 BYTES VERIFIED AND RUN`. The source transport reads directly to 0x01C28000; its maximum-size destination ends just before the harness's 0x01C30000 entry. The harness verifies CRC16, board/ABI bytes, exact image, and the expected return value with argument 60. If it reports an error, record the screen; do not flash anything.
6. Unplug the stick, power-cycle, and verify that MASHINA HYBRID (or whatever was installed) still works normally.

Passing this test validates the read-only C loader with the stage-2 file format and RAM layout in the ROM-started harness. It does not yet establish bootloader cold-start behavior, linked Rust integration on hardware, package compatibility, or power-loss safety.

## Physical result

2026-12-22: device owner reported the exact expected `USB STAGE2 OK / 32768 BYTES VERIFIED AND RUN` screen on FM1. Maximum-size RAM stage loading and execution passed. Post-test return to the original installed firmware was not yet separately reported.
