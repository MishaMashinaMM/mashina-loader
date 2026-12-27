> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 4b — read-only backup preflight

**Recovery gate: the writer is NOT approved for hardware use.** The verified backup reports stock M-VAVE bootloader. [M-Flasher 0.13.0's README](https://github.com/jvitkauskas/m-flasher/blob/v0.13.0/README.md) says stock bootloader + stock firmware cannot enter download mode from its keys; REC at cold start is a feature of m-bootloader. The application-based download-mode command cannot be assumed available after a failed write. Before any actual erase/program or bootloader replacement, establish and physically test application-independent recovery on this same FM1. A stock-bootloader failure may need USB_KEY hardware (see [m-bootloader specification §4.3](https://github.com/jvitkauskas/m-bootloader/blob/6e6aeaa62cda3bcb8dc6487d684b00c6f480379f/docs/SPEC.md#43-recovery-independent-of-a-valid-boot-image); verification on this FM1 is necessary). Do not test the earlier EXPERIMENTAL-WRITES artifact from commit 8715f9c5c36f7bb9292703a1fe770252bcf7acf0. The writer is now cross-linked and host-tested only, not distributed by the new workflow.

The safe preflight verifies the complete backup by comparing every byte against physical NOR while reading the package from USB. It checks device/layout/expected counts and status protection registers (read-only), exercising alternating USB and SPI reads. The preflight binary does not link the write-enable/erase/program functions.

## Stick and launch

Use the same FAT32 USB stick and known HYBRID package as P4a:
- `LOADER/TEST.FWS` — original fwsc copy.
- `LOADER/BEFORE.BIN` — exact verified 1 MiB M-Flasher backup from **this same FM1**, copied and renamed, not an MSB or firmware package. Keep original binary and JSON safe and private on the PC.

Use the latest `mashina-loader-phase4b-PREFLIGHT-ONLY` artifact. If current flash data changed since backup, exact match correctly refuses. Take a fresh verified same-unit backup and replace the copy on the stick if needed.

From PC download mode:

```powershell
.\m-flasher.exe run-ram .\mashina-loader-phase4b-preflight-ram.bin --addr 0x01C30000
```

Within 120 seconds of the prompt, disconnect PC USB, attach powered OTG + stick, hold PLAY for one second. Wait for `BACKUP MATCH OK`, `APP TO WRITE: 127` (count may vary), `RESET TO ERASE: 4` (count may vary), `FULL BACKUP BYTE MATCH`, `USB AND FLASH READ OK`, `RECOVERY CHECK PENDING`, `NO FLASH WRITES`. There is no second confirmation and no way to initiate installation in this build. Report screen. Power-cycle after unplugging stick. Keep the raw backup private.

## Writer design (not yet authorized on hardware)

A separate write-enabled compile-only target seals expected bytes with SHA-256 after FWSC CRCs and profile/device checks, gates arming on an additional explicit PLAY hold, refuses protected flash rather than modifying status registers, replaces only application range [0x4000,0x93000) plus four HYBRID reset-sector erases (0xD6000,0xD7000,0xFC000,0xFD000). App body first, reset sectors next, header last. Each erased/programmed sector is checked, and final verification covers every one of the 256 sectors, including untouched bootloader and final reserve. Source seals bind consistency, not publisher authenticity. Not atomic; no automatic rollback or updater-record cleanup. Hardware erase/program and interrupted-write recovery have not been verified. Do not run the writer until independent recovery is demonstrated.

## Physical test result

The stock-bootloader HYBRID test FM1 reported `BACKUP MATCH OK`, `APP TO WRITE: 127`, `RESET TO ERASE: 4`, `FULL BACKUP BYTE MATCH`, `USB AND FLASH READ OK`, `RECOVERY CHECK PENDING`, and `NO FLASH WRITES`. All 256 physical sectors matched the supplied full backup before any write, the application comparison agreed with P4a, and the preflight's read-only status checks passed. Independent hardware recovery remains the next gate. No device identity or private backup is included in this record.

**Later test note:** P4c independently demonstrated exact physical sector restore and normal boot. P4b's compile-only full writer and the old EXPERIMENTAL-WRITES artifact remain superseded/do not run. P4d is a separate, explicitly experimental same-unit HYBRID app-only path with a fresh verified backup and the owner's explicit risk decision; independent recovery remains unverified. See [P4d](TESTING_PHASE4D.md).
