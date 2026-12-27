> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 8 — actual USB loader handoff (RAM-only launch test)

P7b physically passed filename selection and a standard read-only dry run of SUM-1 on the stock-bootloader FM1. P8 tests the resident candidate's **actual** USB-to-RAM installer launch, not a fixture and not another firmware-specific installer. The bootloader itself is not programmed.

**Physical result (2026-12-22, build 8ba3ead):** Owner reported successful USB installer execution, SELECT forward/backward, OCT buttons and PLAY selection leading to DRY RUN OK. Exact file count and normal reboot were not separately reported. The subsequent generic P8 application write also succeeded: INSTALL OK and working MASHINA SAMPLER after restart (owner report). See [standard write test](TESTING_STANDARD_WRITE.md). The later confirmation-navigation update (3af9dc7) passed on the owner's FM1, 2026-12-27.

## Preparation and test (no flash writes)

1. From the successful [Actions run](https://github.com/MishaMashinaMM/mashina-loader/actions), download and extract **mashina-loader-usb-chain-EXPERIMENTAL**. It contains `mashina-loader-usb-bootstrap-ram.bin` and `LOADER/LOADER.BIN`. They must come from the same artifact; do not use the older P2 fixture or mix builds.
2. Copy **mashina-loader-usb-bootstrap-ram.bin** into the Windows folder containing `m-flasher.exe`. Keep its original filename.
3. Insert the FAT32 stick into your PC. Keep the working `FIRMWARE/` folder and original `.fwsc` files from P7b. In the stick's root `LOADER` folder, replace any previous `LOADER.BIN` with the **new** `LOADER/LOADER.BIN` from this artifact. Create the folder if needed. Do not copy the PC bootstrap binary to the stick. Verify that there is NO `LOADER/BEFORE.BIN` (if present rename the test copy to `BEFORE.OLD`; keep the original recovery backup on PC). This intentionally disables writes. No new backup is needed.
4. Safely eject the stick. Power FM1 on normally, connect PC data cable, open M-Flasher and use DOWNLOAD MODE (choose the unit's MIDI port if asked; do not flash a bootloader). Once the unit is recognized in download mode, close the GUI and open PowerShell in the M-Flasher folder.
5. Run the following command. **The new address is 0x01C48000**, not 0x01C30000:

   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-usb-bootstrap-ram.bin --addr 0x01C48000
   ```

6. Wait for `MASHINA BOOT P8`. Without switching FM1 off, disconnect its PC cable, attach powered OTG and stick, hold PLAY for about one second within the 120-second prompt limit, and release it completely.
7. Expect `USB LOADER VERIFIED` briefly, then `MASHINA LOADER P8` and `STARTED FROM USB - EXPERIMENTAL`. The actual installer has been read from the stick, verified and executed, and immediately remounts the stick. There should be no second PC-cable prompt.
8. Wait for `SELECT FIRMWARE`, showing up to six files at once. Turn SELECT in either direction (or use OCT+/OCT-) to browse. The next/previous 12-entry alphabetical cache is loaded as needed, without a fixed 32-file cap. For a pagination test, put more than 32 trusted packages or distinctly named copies in FIRMWARE; browse across several cache boundaries in both directions and wrap at the ends. Briefly press PLAY once and release it completely to check the highlighted package. Choose any package, not a named-firmware-specific test.
9. Expect `DRY RUN OK`, `DEVICE MATCH OK`, `NO BEFORE.BIN - WRITE DISABLED`, `NO FLASH WRITES`. Different sector counts are normal. The JEDEC ID also appears. The old 856014 and new B36014 parts both follow the same write gates; this particular test remains read-only on either chip because BEFORE.BIN is absent. B36014 writes are enabled but physically unverified, with a warning before write confirmation. Report what appears. Press and release either OCT button to return to the same highlighted file, or wait 120 seconds for automatic return. The list has no idle timeout. Select again with a fresh PLAY press/release to repeat verification. If anything is rejected, report the exact message; do not attempt any write.
10. Turn FM1 off, detach OTG/stick, and switch it on again. Existing musical firmware should be unchanged.

## Design and remaining gates

The PC-started harness is at 0x01C48000; the USB program runs at the tested RAM address 0x01C30000 and clears its own BSS. CI verifies both allocations and the APP1 image size cap. The test harness checks the exact companion size and SHA-256 plus the FM1 APP1, CRC16 and ABI trailer before handing off. Neither the host bootstrap nor the resident candidate writes flash. The actual installer has the existing experimental writer but it cannot arm without an exact full same-unit backup and deliberate second physical confirmation. Never flash LOADER.BIN or the bootstrap.

The resident bootloader size job uses the same source transport and APP1 validation, retaining the upstream menu, normal boot, ROM-download and recovery features. It publishes size logs only, not a flashable bootloader. Its CRC16 is corruption detection, not authentication. Use a trusted loader file. Independent recovery with the hardware dongle is still unverified; no persistent bootloader write is approved during this phase.

