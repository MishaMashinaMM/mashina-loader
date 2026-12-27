> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 1 — first hardware test (RAM ONLY)

**Do not flash these files**. `mashina-loader-ram.bin` is a temporary RAM program, not a musical firmware, bootloader or `.fwsc`. The probe has no flash-write routines. Loading an untrusted RAM executable can be dangerous; use only this project's matched build artifact. Have your existing musical setup backed up. Do not use your only live-performance unit for development testing.

## Files

- `mashina-loader-ram.bin`: flat executable, linked at `0x01C30000`.
- `LOADER/PROBE.BIN`: 2,048 bytes, only the matching build's exact image accepted.
- `SHA256SUMS`, `SOURCE-COMMIT.txt`, `BUILD-LOG.txt`: build identification and checks.

## Windows / FM1

1. Extract a successful Actions artifact. Copy the **LOADER** folder to the root of a FAT32 USB stick, using the same powered USB OTG arrangement that already works with MASHINA. Keep the test stick free of other firmware files for this phase. The result should be `LOADER/PROBE.BIN`.
2. Use a charged, test FM1 and an ordinary USB data cable to your computer. Use M-Flasher from https://github.com/jvitkauskas/m-flasher (a release with the `run-ram` CLI command; inspect `--help` first). Back up the device and enter its **Download mode** through M-Flasher before running the probe. If M-Flasher suggests installing a bootloader, choose **NO**. Do not choose flash, restore or firmware installation.
3. In PowerShell in the artifact directory, run the following command with your M-Flasher executable on PATH (or give its actual path):

   ```powershell
   m-flasher run-ram .\mashina-loader-ram.bin --addr 0x01C30000
   ```

   Do not add `--call` or `--read`. The probe does not return to the ROM USB service; a warning that the jump could not be confirmed can be normal. The FM1 display is the result. If nothing appears, stop, disconnect and power-cycle the FM1 (normal firmware should return). Do not install anything to troubleshoot this test.
4. **You have up to 120 seconds to confirm PLAY before the test cancels.** When the screen prompts, unplug the computer's cable, connect the powered OTG stick, then hold **PLAY** for about a second. USB host mode is not enabled until this physical confirmation. Do not have the PC USB connection and powered OTG connection connected simultaneously.
5. Expected final screen is `USB RAM EXEC OK` / `2048 BYTES VERIFIED AND RUN` in green. If USB error, read failed, or a blank/frozen screen, take a photo or note the exact screen. USB host enumeration from ROM/RAM, display setup and key scanning passed on the MASHINA HYBRID test unit.
6. Unplug the stick, switch FM1 off, then switch it on again. Confirm that the same original firmware still boots and works. No firmware or projects should have changed.

Optional negative test after the successful pass: use a copy of the fixture with one byte changed; repeat and confirm `READ FAILED / FIXTURE BYTES DO NOT MATCH`. Never use an arbitrary executable file as the fixture. A different-size fixture is rejected earlier. This is a deliberately nonpersistent test only.

## Recorded hardware result

- MASHINA HYBRID FM1: `USB RAM EXEC OK`; original firmware resumed and worked after a power-cycle (reported by device owner, 2026-12-22).
- An earlier attempt reached the confirmation timeout; restart and repeat promptly. No flash write was attempted.
