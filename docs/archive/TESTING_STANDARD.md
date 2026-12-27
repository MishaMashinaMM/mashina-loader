> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Standard FM1 installer (Phase 7a) — experimental RAM build

This replaces the workflow of creating a firmware-specific experimental installer for each destination firmware. It is not a released standalone USB bootloader. The SUM-1-specific P6b hardware test is discontinued.

## Scope

- Both old 1 MiB NOR (JEDEC 856014) and new 1 MiB NOR (JEDEC B36014, UCUN UC25HQ80) are write-enabled using the M-Flasher/m-bootloader standard NOR protocol. Old-chip writes have been physically exercised in earlier stages; new-chip writes are experimental and not physically verified. No automatic unprotect or status-register changes are allowed. FM-1 / MiniFM package identity, matching physical key, supported single-bank application structure. App extent is determined by validated `flash.bin` and PRCT metadata, not a fixed version-specific end.
- Raw application and explicitly addressed whole-sector type-101 resources are copied only within their validated ranges. Unknown and unaddressed members or resources, protected bounds and overlapping regions are refused. Embedded OTA program is not executed.
- Boot flash 0x0000–0x3FFF and unit reserve 0xFF000–0xFFFFF are never writable. Unspecified sectors are not erased. This is a standard install, not an automatic firmware-specific clean reset; resources may overwrite old data and the new firmware may reinitialize storage on first boot.
- Before writing: package integrity, key, geometry, device flash protection, complete fresh original 1 MiB backup, and a separate physical confirmation. All sectors are verified after writing. Source fingerprints and SHA-256 seals check consistency, not publisher authenticity; use a trusted compatible package.
- Interrupted writes are not atomic. Independent recovery on stock bootloader has not been demonstrated. A backup alone is not proof of recovery. Do not use as a production updater or attempt a persistent bootloader installation.

## Build and verification

`make phase7a-test` runs portable synthetic package tests and independently compares all bytes of the simulated NOR; scenarios include arbitrary IDs/tags, varying application bounds, a corrupt current app, addressed resources, wrong model, overlap, forbidden ranges, source damage and backup mismatch. Earlier host tests remain regressions. `make phase7a-ram` builds the RAM artifact and checks its ELF address bounds. GitHub CI uploads `mashina-loader-standard-FWSC-EXPERIMENTAL` with `mashina-loader-standard-ram.bin`, checksums, source commit and build log.

## Hardware status

The standard parser/planner has passed real hardware read-only tests in P7b and P8. Generic execution of the P8 writer physically succeeded with MASHINA SAMPLER on a stock-bootloader old-chip FM1. The owner reported INSTALL OK and successful boot/function after restart. Do not substitute this binary for an ordinary firmware package or install it permanently. The RAM harness still reads a chosen package copied as `LOADER/TEST.FWS` and a fresh exact same-unit backup copied as `LOADER/BEFORE.BIN` (1,048,576 bytes). This is a temporary test interface, not the planned native .fwsc filename browser. Use the later native P8 browser build and the [standard write test procedure](TESTING_STANDARD_WRITE.md) rather than the older fixed-path P7a harness. Independent recovery remains unverified and an interrupted write may require hardware recovery. No additional SUM-1-specific hardware test is required.

The final design calls for the resident USB bootstrap, selectable original .fwsc filenames, normal boot without a stick, and independent recovery. The current standard engine validates the standard boot head/key records, rather than relying on a particular musical firmware. Stock boot has been physically tested; verification with m-bootloader and its retained key/layout records is still required. The standard writer itself does not depend on any MASHINA firmware being present.

