> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 3a — read-only FWSC inspection (RAM ONLY)

**No flash write, no package code execution, no installation.** The probe checks the outer package identity, UFW header and list CRCs, member bounds and overlaps, raw `flash.bin` CRC, and the inner flash header CRC. It reports raw CRC differences for other members, whose encryption/checksum semantics are not fully established. Application layout/key compatibility and actual update safety are NOT checked yet.

1. Extract `mashina-loader-phase3-RAM-ONLY` from a successful Actions build.
2. Make a **copy** of an existing genuine FM1 `.fwsc` package (preferably your working MASHINA HYBRID build, not a random download). Rename that copy to `TEST.FWS` and put it in the `LOADER` folder at the root of the usual FAT32 stick (`LOADER/TEST.FWS`). The 8.3 name makes this initial proof independent of long-filename support. Keep the original firmware file unchanged. No synthetic package is needed on the device.
3. Enter M-Flasher Download mode with the PC cable and no OTG. Never choose an install/flash operation. From the M-Flasher directory, run:

   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-phase3-ram.bin --addr 0x01C30000
   ```

4. The display reads MASHINA LOADER P3. **Within 120 seconds**, unplug PC USB, connect powered OTG with the stick, release PLAY if held, then hold PLAY about a second. Let the read finish; larger packages take longer.
5. Expected: `FWSC READ OK`, package identity (underscore shown as a space), flash byte count, `FLASH CRC AND HEADER OK`, other raw CRC mismatch count, and `READ ONLY - NOT INSTALL READY`. An error screen is also useful; report the exact text and original package filename. A positive result does not authorize flashing, and a rejection may mean an unrecognized but valid package layout.
6. Unplug stick and restart FM1, verifying its original firmware still works.

Initial limits: 4 KiB–16 MiB physical package, 20–64 identity prefix blocks, up to 32 members, ASCII FM-1 numeric-version identity, AC791N header, unique type-0 flash.bin. These are deliberate experiment bounds, not blanket assertions about every valid FM1 firmware. Tests use synthetic, non-executable containers; no copyrighted firmware packages are bundled.

## Hardware result

2026-12-22: owner confirmed `FWSC READ OK` on a real FM1 using the firmware-package copy at `LOADER/TEST.FWS`. The initial missing-file error was resolved by using the documented 8.3 test name. Exact identity, byte count and post-test original firmware restart were not separately reported. This validates the read-only outer package inspection on hardware.
