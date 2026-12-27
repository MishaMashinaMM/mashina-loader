> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 4c — one-sector physical erase + restore

**Experimental write test. Not an installation.** A stock-bootloader HYBRID FM1 passed the full-backup preflight, but independent unbricking hardware is not verified; at the owner's request that gate is postponed for this tightly constrained test only. A full firmware install or bootloader rewrite remains separately gated. Physical erase/program is untested. An interrupted/failed write can damage the test sector and cause loss of HYBRID data; the verified same-device backup remains necessary. No guarantee of recovery from hardware malfunction.

The exact only permitted 4 KiB sector is `0xD6000..0xD7000` — one of four existing HYBRID clean-install reset sectors, outside the application package and boot area. The associated build compiles the NOR driver with **only this sector** as its erase and page-program allowlist. It performs normal P4b exact full backup and package checks before a separate confirmation; rechecks the original sector against its preflight SHA-256 and current flash, rejects blank originals, erases, verifies all FF, restores original non-FF pages and checks exact readback. Then it compares all 256 sectors byte-for-byte against the original, sealed backup. No permanent changes are intended. Do not use the compile-only full installer.

Use the same FAT32 stick: `LOADER/TEST.FWS` and the verified matching same-unit backup copy `LOADER/BEFORE.BIN`. If HYBRID ran after the backup, take a fresh verified copy and preserve the old backup. Use the successful artifact `mashina-loader-phase4c-ONE-SECTOR-TEST`.

```powershell
.\m-flasher.exe run-ram .\mashina-loader-phase4c-one-sector-ram.bin --addr 0x01C30000
```

Within 120 seconds of initial prompt disconnect PC, attach powered OTG/stick, hold PLAY. Wait for `BACKUP MATCH OK`, `TEST SECTOR: 0D6000`, `ERASE + RESTORE ORIGINAL`, `ONLY THIS RESET SECTOR`. No writes yet. If accepting the bounded test risk, release then hold PLAY for two seconds within the second 120-second window. Keep stable power and OTG throughout. Wait for `SECTOR TEST OK`, `ERASE + RESTORE OK`, `VERIFIED SECTORS: 256`, `ORIGINAL FLASH MATCH`, `NO APP OR BOOT WRITES`. Report result before normal reboot. If rejected before confirmation no data was written; if `INSTALL STOPPED` after confirmation, report exact reason/sector and keep backup. Do not run a full installer.

## Physical result

The owner supplied photographs showing `BACKUP MATCH OK` and the 0D6000 erase/restore confirmation, followed by `SECTOR TEST OK`, `ERASE + RESTORE OK`, `VERIFIED SECTORS: 256`, `ORIGINAL FLASH MATCH`, and `NO APP OR BOOT WRITES`. The previously nonblank sector was erased and reprogrammed on the physical 0x856014 NOR, and all 1,048,576 bytes matched the original backup afterwards. This verifies raw flash erase/program/readback while USB host is active. The owner subsequently confirmed that HYBRID starts and works normally after power cycle. Independent recovery remains unverified. No full app rewrite or bootloader modification was performed.
