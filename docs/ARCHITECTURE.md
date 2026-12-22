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

The RAM install engine uses the package's validated `flash.bin` extent and addressed resources to build a per-sector source map, CRC32 fingerprints and sector allowlist. The shared writer seals original and intended bytes with SHA-256, skips byte-identical sectors, writes the header last and compares every physical sector at the end. The write driver separately enforces the validated mask and hard protected bounds. No known current app header or family tag is needed. The supported geometry is still the tested JEDEC 856014 1 MiB part; a new NOR protocol or unsupported package format needs validation, not a new firmware profile. No extra user-storage erase is made. The installed app's own storage initialization remains its responsibility. P7a is experimental and has not yet been run on hardware. See [standard installer scope](TESTING_STANDARD.md).

## Phase 7b: native file selection and read-only default

The browser scans the root FAT32 `/FIRMWARE` folder, validates VFAT long-name sequence, checksum and padding, and recognizes the complete case-insensitive `.fwsc` extension. A bounded list of up to 32 candidates is sorted by display name; each candidate retains the exact first cluster and byte length, plus its unique short alias. Unicode names remain selectable, with non-ASCII glyphs shown as question marks and the short alias as a second identifier. It refuses ambiguous entries and bounded traversal errors rather than guessing. PLAY short press/release advances; a long hold selects. Neither action permits flash writes. The selected file goes through the same metadata-driven engine as P7a. When the backup path is absent the unit performs the normal read-only package and physical compatibility comparison and displays DRY RUN OK with no write path. An invalid, mismatched or unreadable backup is an error, never a bypass. Only a fresh exact backed-up unit plus a separate physical confirmation can arm the existing writer.

P7a cross-build passed. P7b is a RAM-only entry, not a persistent bootloader, and browser tests are host-only until hardware validation. See [P7b testing](TESTING_BROWSER.md). Next: integrate the actual second-stage installer with a recovery-capable resident USB bootstrap. Confirm independent recovery before persistent bootloader writes. No requirement for a dedicated hardware test of each musical firmware.
