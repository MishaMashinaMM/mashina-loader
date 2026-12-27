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

Phase 1 link budget is not a bootloader size result. No claim of cold-boot USB enumeration until physically tested. The first probe deliberately contains no flash erase/program code. P4b adds a separate experimental write-enabled RAM compile-check target, withheld pending independent recovery. The distributed P4b preflight and earlier probes remain read-only.

## Next: bootloader integration and size gate

m-bootloader has a compressed boot image in `[0x0000, 0x4000)` and documented 16,112-byte maximum boot payload; at the upstream Rust port's reported 14,112 bytes, the nominal spare space is only 2,000 bytes. This is not enough evidence a USB stack fits. Adapt the FM1-specific SD path to a USB MSC read-only block transport, keeping small FAT32 fixed-path loader and ROM recovery. Use a pinned upstream baseline, maintain board identity and key record, build the **whole** bootloader and enforce the upstream compressed image cap. If it doesn't fit, consider removing only optional UI/SD/MIDI functionality after discussing tradeoffs, or a bounded, audited stage region. Do not silently reserve application/preset sectors: non-MASHINA firmware may own them.

A second-stage program can be larger because it loads into RAM from USB; the bootloader should read only the stage file, validate board-specific header, size and integrity before its entry, and report errors without erasing anything. A checksum detects corruption, not trust; stage 2 must come from a trusted project release and ideally be authenticated in the later production design. The RAM-only probe's exact allowlist is deliberately stricter than future stage-2 policy.

## Package and write safety (standard engine)

- Parse `.fwsc` physical identity markers and embedded logical UFW directory; strict lengths, offsets and arithmetic checks; check model, flash capacity/chip, key compatibility and full package integrity before erasing.
- Do not execute an updater embedded in the package. Use trusted common installer code to install the validated application; preserve boot head and unit reservation. Different firmware packages may have different layout regions; don't assume MASHINA's fixed application end is universal. Derive write bounds from the validated single-bank application image and explicitly addressed resources within declared data regions. Do not infer reset sectors or require a known source or destination firmware profile. Reject unsupported members, geometry and layouts.
- A bootloader and key/calibration identity must survive a failed install. A full device dump is distinct from a synth project/sample backup. Require independently verified device-specific flash dumps and a known recovery path before any bootloader write; leave the other FM1 unchanged.
- Erase/program only allowed aligned sectors, validate each readback; design interrupted installs so the bootloader still starts and can recover (including if the app is incomplete). Reject arbitrary raw flash images, other board targets and packages requiring boot head replacement until deliberately supported.
- Keep REC/ROM download entry available even with no USB stick, no application or a damaged one. Recovery and normal boot must be tested before publishing a flashable build.

Phase 4b gates the first same-family HYBRID install on an exact full flash comparison with a verified backup on USB, the supported JEDEC chip, and a second physical confirmation. Source sectors are checked against the original CRC32 plan and SHA-256 seals of the intended bytes. The installer verifies every erased and programmed sector and finally all 256 sectors, including untouched ranges, without modifying the boot head or factory reserve. The stock recovery path is retained; actual interrupted-write recovery remains to be demonstrated. See [P4b](TESTING_PHASE4B.md).

**Recovery gate:** the backed-up FM1 has the stock M-VAVE bootloader. M-Flasher v0.13.0 documents that cold REC is provided by m-bootloader, not stock bootloader with stock firmware. Do not assume application-based SysEx download mode after corrupted application. Verify independent recovery before permitting either write-enabled installer or bootloader replacement.

Phase 4c narrow exception: the independent recovery check is postponed for a single non-application HYBRID reset sector erase and restore only. The hardware write allowlist itself is limited to 0xD6000, originally verified backup bytes are restored and all 256 sectors are compared to the original. This is not a full installer or bootloader replacement and does not establish recovery from an interrupted app/bootloader install.

P4c physical erase/program and exact full-flash verification passed, with normal HYBRID reboot confirmed. P4d adds an experimental same-unit same-family full app write option, not a production path: stock recovery is unverified, full original backup and deliberate physical write consent are required, and a failed partial install may need independent recovery hardware. The original bootloader and calibration reserve are excluded. No permanent loader installation yet.

**P4d physical result:** full HYBRID application installation passed with the original stock bootloader, 127 application sectors replaced, four clean reset sectors erased, complete 256-sector byte verification, and normal HYBRID reboot with factory sounds. P5b then physically passed HYBRID → MASHINA and project save/load after reboot. SUM-1 passed P3c device comparison; its dedicated P6b write test is discontinued.


## Phase 7a: standard installer, not a firmware database

The RAM install engine uses the package's validated `flash.bin` extent and addressed resources to build a per-sector source map, CRC32 fingerprints and sector allowlist. The shared writer seals original and intended bytes with SHA-256, skips byte-identical sectors, writes the header last and compares every physical sector at the end. The write driver separately enforces the validated mask and hard protected bounds. No known current app header or family tag is needed. The standard engine enables both known 1 MiB FM1 parts, JEDEC 856014 and B36014, using the fixed geometry and standard upstream single-bit NOR operations. The older part has been physically exercised; B36014 write behavior is experimental and has not been validated on a physical unit by this project. The common status/protection and bounded erase/program/readback gates are unchanged; no attempt is made to rewrite protection registers. A new NOR protocol or unsupported package format needs validation, not a new firmware profile. No extra user-storage erase is made. The installed app's own storage initialization remains its responsibility. The generic P8 engine physically passed its first actual application install and MASHINA SAMPLER restart on the old-chip stock-bootloader unit; other devices remain experimental. See [standard installer scope](TESTING_STANDARD.md).

## Phase 7b: native file selection and read-only default

The browser scans the root FAT32 `/FIRMWARE` folder, validates VFAT long-name sequence, checksum and padding, and recognizes the complete case-insensitive `.fwsc` extension. The browser uses a constant-RAM 12-entry sorted cache, not a fixed directory file-count cap. Each page scans the directory and keeps the nearest alphabetical batch beyond its anchor; reverse scans retain the preceding batch. Each candidate retains the exact first cluster and byte length, short alias, and physical entry location. The actual FAT volume bounds and cycle detection protect against corrupt directory chains, replacing the arbitrary 1024-sector traversal limit. Unicode names remain selectable, with non-ASCII glyphs shown as question marks and the short alias as a second identifier. Before opening the highlighted file, a full directory recheck rejects any changed entry or competing FWSC with the same alias or first cluster, even across separate pages. A changed count, missing page anchor or traversal error also stops the operation. A six-row viewport highlights the selected filename; the SELECT encoder scrolls in both directions, OCT-/OCT+ are alternatives, and one PLAY press/release selects for checking. Only the two affected rows are redrawn unless the viewport scrolls. Crossing a cache boundary may briefly show LOADING MORE FILES; directory scans preserve alphabetical ordering without storing all names in RAM. Neither browse nor select permits flash writes. The selected file goes through the same metadata-driven engine as P7a. When the backup path is absent the unit performs the normal read-only package and physical compatibility comparison and displays DRY RUN OK with no write path. An invalid, mismatched or unreadable backup is an error, never a bypass. Only a fresh exact backed-up unit plus a separate physical confirmation can arm the existing writer.

P7a cross-build passed. P7b is a RAM-only entry, not a persistent bootloader. The owner reported successful native browser selection and read-only dry run of SUM-1 on physical FM1; no writes. See [P7b testing](TESTING_BROWSER.md). Next: integrate the actual second-stage installer with a recovery-capable resident USB bootstrap. Confirm independent recovery before persistent bootloader writes. No requirement for a dedicated hardware test of each musical firmware.

## Phase 8: real USB-to-RAM handoff

The small resident candidate now reads the actual second-stage installer directly to the proven RAM-app entry 0x01C30000 instead of the Phase 2 fixture's 0x01C28000. The flat APP1 image includes a board/ABI trailer and CRC16, capped at 32 KiB including its trailer. The P8 PC-started bootstrap exactly matches a companion image using SHA-256 before entering it; the eventual resident bootstrap uses the same C read path, with its own APP1 validation (not a cryptographic signature).

| RAM range | Purpose |
|---|---|
| 0x01C02000..0x01C0A800 | Upstream resident bootloader code, data, stack; untouched by RAM app |
| 0x01C20000..0x01C30000 | Existing ROM flash loader slots; not written by P8 chain |
| 0x01C30000..0x01C38000 | Bounded APP1 file transfer (up to 32 KiB including trailer) |
| 0x01C30000..0x01C48000 | Complete stage-2 linked image and BSS, checked by ELF tooling |
| 0x01C48000..0x01C58000 | Temporary PC-started bootstrap harness; separate from APP1 image and BSS |
| 0x01C78000..0x01C7C000 | The same RAM stacks already used on hardware |
| 0x01C7FD80 onward | Boot/update retained region, untouched |

The bootstrap closes USB before jumping. The app initializes its own BSS, stacks and hardware, remounts the existing stick and shows the P7b browser directly. It is non-returning and does not depend on the resident caller remaining live. A standard installer may touch only package-authorized application/resources after an exact same-unit backup and separate confirmation; no backup means dry run. The P8 RAM read-only test deliberately omitted the backup and physically passed (USB handoff, SELECT both ways, OCT navigation and PLAY selection to DRY RUN OK). The next physical gate also passed: generic P8 installation of MASHINA SAMPLER, INSTALL OK and normal firmware operation after reboot while retaining the stock bootloader. The confirmation UX now requires a second independent PLAY press/release rather than a timed hold. A fresh-release gate and debounce prevent a preceding keypress from carrying over. Both the read-only dry-run and write-confirmation dialogs return to the same highlighted browser entry on a fresh OCT press/release or after 120 seconds; timeout wins over pending input. The installer discards the previous plan and authorization before returning, keeps the mounted USB and read-only flash session, and revalidates the selected package and backup from scratch on selection. The browser has no idle timeout. A new release gate prevents held dialog buttons from becoming new browser input. Automatic on-stick backup generation and persistent USB boot remain to be validated. The size workflow evaluates the complete compressed native m-bootloader candidate at the pinned baseline; it exports only logs and measurements. Cold-start USB behavior, independent recovery and physical bootloader installation are separate, unverified gates. The RAM application installer checks the common boot/key layout without needing stock-specific musical application code; stock has physically passed, unmodified m-bootloader is untested. Standalone USB startup requires the USB-capable resident derivative, regardless of which original bootloader was installed before it.



## Phase 9A — full raw USB recovery backup

P8 confirmation navigation physically passed on the stock-bootloader old-chip FM1 (build 3af9dc7, owner report 2026-12-27). The new isolated backup-only utility shares the proven NOR reader, LCD/PLAY launch harness and the FAT32 write transport adapted from MASHINA's USB backup implementation at 730eace. It streams 512-byte blocks, verifies them against NOR before publishing, creates a new BACKnnnn.BIN without replacing existing files, flushes the stick and compares the actual reopened FAT chain against NOR again. P9A includes neither the standard installer nor NOR arm/erase/program code. See [USB backup test](TESTING_USB_BACKUP.md) for the first hardware check and restrictions; integration into the P8 browser and permanent boot remain separate.
