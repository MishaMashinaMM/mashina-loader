# Architecture and safety milestones

## Goal

Normal power-on starts the currently installed FM1 application. Holding PLAY at power-on opens a firmware-independent recovery menu. The menu can load a RAM installer from `/LOADER/LOADER.BIN` on a FAT32 powered USB stick; the installer lists compatible packages in `/FIRMWARE`. It installs one firmware at a time without rewriting the bootloader. A normal power-cycle without the stick boots the installed firmware. Keep the existing ROM download-mode escape independent of USB storage.

This is not multiboot from internal flash. It is not an app feature shared by only MASHINA-derived firmwares. We must not assume that all third-party packages share the same storage ABI or flash layout.

## First boot-independent proof (no flash write)

Use M-Flasher's `run-ram` developer function in the mask-ROM download mode, not a normal `.fwsc` installer. The probe lives in RAM and turns off the ROM USB device before prompting for a powered OTG stick and explicit PLAY confirmation. It reads the fixed 8.3 pathname `LOADER/PROBE.BIN`. Its whole 2 KiB image is checked against the byte-exact companion generated when the probe was built, not merely a checksum. The fixture entry can only return a constant; it has no MMIO, flash or storage calls. The file is copied to a disjoint reserved RAM address and called there. This tests physical USB mount, block I/O, FAT32, RAM loading and execution separately from persistent bootloader modification.

| Range (half-open) | Phase 1 use |
|---|---|
| `0x01C30000..0x01C48000` | probe code, globals and BSS, link and ELF checked |
| `0x01C50000..0x01C50800` | exact known 2 KiB fixture, RAM only |
| `0x01C78000..0x01C7A000` | user stack reserve towards top |
| `0x01C7A000..0x01C7C000` | supervisor stack reserve towards top |
| `0x01C7FD80` and above | retained boot mailbox, left untouched by probe |

Phase 1 link budget is not a bootloader size result. No claim of cold-boot USB enumeration until physically tested. The current project deliberately includes no flash transport/erase/program source.

## Next: bootloader integration and size gate

m-bootloader has a compressed boot image in `[0x0000, 0x4000)` and documented 16,112-byte maximum boot payload; at the upstream Rust port's reported 14,112 bytes, the nominal spare space is only 2,000 bytes. This is not enough evidence a USB stack fits. Adapt the FM1-specific SD path to a USB MSC read-only block transport, keeping small FAT32 fixed-path loader and ROM recovery. Use a pinned upstream baseline, maintain board identity and key record, build the **whole** bootloader and enforce the upstream compressed image cap. If it doesn't fit, consider removing only optional UI/SD/MIDI functionality after discussing tradeoffs, or a bounded, audited stage region. Do not silently reserve application/preset sectors: non-MASHINA firmware may own them.

A second-stage program can be larger because it loads into RAM from USB; the bootloader should read only the stage file, validate board-specific header, size and integrity before its entry, and report errors without erasing anything. A checksum detects corruption, not trust; stage 2 must come from a trusted project release and ideally be authenticated in the later production design. The RAM-only probe's exact allowlist is deliberately stricter than future stage-2 policy.

## Package and write safety (later, not implemented)

- Parse `.fwsc` physical identity markers and embedded logical UFW directory; strict lengths, offsets and arithmetic checks; check model, flash capacity/chip, key compatibility and full package integrity before erasing.
- Do not execute an updater embedded in the package. Use trusted common installer code to install the validated application; preserve boot head and unit reservation. Different firmware packages may have different layout regions; don't assume MASHINA's fixed application end is universal. Require an explicit supported layout policy for each confirmed package family.
- A bootloader and key/calibration identity must survive a failed install. A full device dump is distinct from a synth project/sample backup. Require independently verified device-specific flash dumps and a known recovery path before any bootloader write; leave the other FM1 unchanged.
- Erase/program only allowed aligned sectors, validate each readback; design interrupted installs so the bootloader still starts and can recover (including if the app is incomplete). Reject arbitrary raw flash images, other board targets and packages requiring boot head replacement until deliberately supported.
- Keep REC/ROM download entry available even with no USB stick, no application or a damaged one. Recovery and normal boot must be tested before publishing a flashable build.
