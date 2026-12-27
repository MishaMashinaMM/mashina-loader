> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 7b — native FWSC browser and standard installer (experimental)

This is the same common package-driven engine as P7a, now with a real FAT32 file browser. Nothing is installed permanently during RAM startup. No separate installer or test procedure for individual musical firmware is needed.

## One read-only physical test

1. Keep FM1's existing musical firmware running normally. Prepare the same known-working FAT32 stick and powered OTG adapter.
2. Connect the stick to the PC. In the root of the stick create a folder named **FIRMWARE**. Copy two or more trusted FM1 packages into it, keeping their actual filenames and `.fwsc` extensions. Do not rename them to .FWS; the new browser ignores legacy TEST.FWS. No new backup is needed for this test. If the stick already contains `LOADER/BEFORE.BIN`, move this test copy to the PC (keep the original recovery backup) or rename it to BEFORE.OLD. Confirm that the stick contains no file named LOADER/BEFORE.BIN. This deliberately disables writes.
3. Eject the stick from the PC.
4. From the successful [Actions run](https://github.com/MishaMashinaMM/mashina-loader/actions), download and extract the artifact **mashina-loader-browser-FWSC-EXPERIMENTAL**. Copy **mashina-loader-browser-ram.bin** to the same Windows folder as m-flasher.exe; keep the binary's name unchanged.
5. Connect FM1 to the PC as in the earlier tests and enter download mode. In PowerShell, in the M-Flasher folder, execute:

   ```powershell
   .\m-flasher.exe run-ram .\mashina-loader-browser-ram.bin --addr 0x01C30000
   ```

6. Wait for **MASHINA LOADER P7B**. Do NOT turn off FM1. Disconnect the PC USB cable. Connect the powered OTG adapter with the prepared stick. Within the first 120-second timeout, hold PLAY for approximately one second, then release it completely.
7. Wait for SELECT FIRMWARE. The screen shows six filenames at once, the selected row highlighted, its short alias and position. Turn SELECT clockwise to advance, counterclockwise to go back. OCT+/OCT- are alternative browse controls. The list wraps and scrolls, loading additional 12-entry alphabetical batches automatically. There is no fixed 32-file cap. Release PLAY completely after the initial prompt.
8. Choose any one of the packages, press PLAY once briefly and release it completely. This begins the package/device checks. The browser has no idle timeout. Selection does NOT flash anything.
9. Wait for DRY RUN OK, DEVICE MATCH OK, NO BEFORE.BIN - WRITE DISABLED, NO FLASH WRITES. Report the screen. Application, resource and change counts depend on the selected package; different counts are normal. Press and release either OCT button to return to the same highlighted file, or wait 120 seconds for automatic return. Select again with PLAY to repeat verification. If rejected, report the exact message. Do not perform a write test yet.
10. Power FM1 off, disconnect OTG and stick, then power it on normally. The musical firmware should remain unchanged.

## Actual installation is a separate experimental gate

If and only if a fresh exact same-unit 1 MiB backup is present as LOADER/BEFORE.BIN, the standard installer offers BACKUP MATCH OK and a second, separate debounced PLAY press/release to authorize writes. A backup mismatch, unsupported package, geometry or flash protection conditions stop the installer. Both old NOR 856014 and new NOR B36014 can pass the same write gates. B36014 write support is experimental, with a warning at confirmation; no physical write test has yet been performed on that part by this project. Use a trusted firmware known to support the specific hardware and ensure independent recovery is available before testing writes. Do not perform that confirmation during the read-only test. The original stock bootloader's independent recovery is still unverified. A power interruption during writes could require independent hardware recovery. Refer to [P7a scope](TESTING_STANDARD.md).

The browser pages through visible regular files without a fixed file-count limit, with genuine VFAT long names (maximum 255 code units, case-insensitive .FWSC suffix) in a single root FIRMWARE folder. It does not browse subfolders or follow malformed long-name records. Names appear in uppercase with a limited font; non-ASCII characters are shown as question marks, long names are abbreviated in the list, and the unique short alias is included as a disambiguator. It selects the original file's cluster/length, not a file rebuilt from the displayed filename. No `.fwsc` package code is executed.

The persistent firmware-independent USB boot bootstrap is still pending. This RAM build must be started through M-Flasher's run-ram command, never through a normal firmware install.

