# Phase 10 — resident USB boot and independent recovery

## Entry status

P9B hardware passed on the owner's old-chip (856014) FM1 with stock bootloader (2026-12-27, build ac016d5). Full raw backup creation, backup/confirmation flow and standard USB install have been physically tested; the owner reported successful destination firmware startup. New-chip (B36014) and m-bootloader hardware remain unverified; the standard RAM installer continues to enable both supported NOR IDs.

The pinned m-bootloader derivative's complete compressed boot image fits the original slot: [P9B resident size job](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/52092221167), 2,776 + 12,892 = 15,668 / 16,112 payload bytes, 444 spare. This is a size measurement, not a bootable release. The resident stage replaces the SD entry with a USB reader and loads the existing bounded APP1 stage from `LOADER/LOADER.BIN` into RAM; the installed musical application is not involved. Once the resident bootloader is installed and validated, routine compatible FWSC installs should need only the powered OTG stick. Initial installation of the resident loader is a separate PC-side operation.

## Independent recovery test result (2026-12-27)

**ROM entry and repeated full-flash read: PASS (owner report).** The owner has a Seeed Studio XIAO RP2040 with FM-1 Transporter v0.1.0, a female Dupont USB-C pigtail with D+/D−, signal ground, shield and VBUS. Signal ground was distinguished from shield using a read-only MicroPython continuity test with the cable unplugged. Verified wiring: D6 green D+, D7 white D−, ground to GND, shield and red VBUS disconnected. COM7 console and COM6 data (Windows; verify again after reconnecting). Cold start produced USB_KEY ACK, VID=4C4A PID=8057, `WL80UBOOT1.00`, `UBOOT READY`, and the LCD stayed blank. The owner confirmed both complete `fm1t.py dump` reads and their SHA-256 equality passed. Backups `FM1-before-resident-A.bin` and `FM1-before-resident-B.bin` are kept on the owner's PC. No NOR writes were made. Normal app restart after leaving this recovery session was confirmed successful.

The original Transporter hard-restricts write operations to [0x4000,0x93000). It cannot recover a damaged boot head with its regular write path. A separate [experimental boot-only recovery helper](../recovery/README.md) is intended to fill that gap; it changes only the dedicated XIAO build's write range, uses a distinct command and validates the same-unit reference pair and non-boot contents. The normal Transporter and generic FM1 FWSC installer remain unchanged. The helper's plan and range tests passed on the host; the dedicated XIAO build and both CI jobs passed. **Physical dry run: PASS (2026-12-27, build 4b0a0b1).** Two live 1 MiB reads of the same FM1 matched each other and the two original reference dumps exactly, with matching SHA-256 values. The helper reported `Non-boot bytes match reference EXACTLY`, `Boot sectors to restore: none`, and `BOOT ALREADY MATCHES - NO FM1 FLASH WRITES`. Actual boot-sector restoration remains physically untested. The next gate is the documented upstream m-bootloader transition, not the experimental resident image.

## Official m-bootloader baseline (2026-12-27)

**Stock → official v3.1-f71b87f: PASS.** M-Flasher 0.13.0 wrote and verified the four boot sectors (0x00000–0x03FFF) on the same old-chip FM1. Normal MASHINA startup, PLAY recovery menu (APP OK, flash 856014 1024K), and cold REC ROM download passed. M-Flasher identified the installed FM1 bootloader, app OK and original key 980F. The owner captured a fresh 1 MiB m-bootloader reference and compared it against M-Flasher's automatic pre-write backup: boot bytes changed; every non-boot byte was identical, including app, user data and reserve. No experimental resident image has been flashed. The generic USB RAM installer on m-bootloader and physical boot-only recovery writes remain to be tested.

## Gates, in order

1. **Independent recovery, before boot writes.** Hardware ROM entry and repeated full-flash reading have passed (details above). Preserve the original PC backups; the dedicated restore helper read-only check with an unchanged boot head has passed. Review the upstream M-Flasher write plan and agree on the recovery procedure before attempting any boot-sector write. Do not deliberately corrupt flash to test entry. Leave another working FM1 unchanged.
2. **Baseline m-bootloader transition.** Only after the independent recovery gate and an explicit agreed test procedure, use the upstream documented bootloader installation path. Preserve the same-unit original stock backup and key/reserve. Verify bootloader identification, normal musical application boot, cold REC ROM download and a fresh reference dump. Check that the standard USB RAM installer works from the m-bootloader configuration as well.
3. **Resident candidate.** Review exact boot image, stage bounds, key preservation, fallback paths and ROM entry; authorize a separate named artifact only after the prior gates. Validate normal boot, cold ROM recovery, behavior with no stick or invalid/missing LOADER.BIN, and cold USB-to-RAM startup. Do not infer success from the size job.
4. **Standalone install.** From cold boot, open the USB firmware browser, create a verified numbered recovery backup, cancel/reselect and install a compatible FWSC with the existing P9B gates, then reboot into that firmware. Repeat USB entry independently of the musical firmware. Exercise new-chip hardware with an owner of that revision when available; retain explicit tested/untested status.

Keep the current physically tested P9B RAM artifact available. No bootloader replacement or experimental resident flashing is authorized by this document.

## Recovery references

- [M-Flasher](https://github.com/jvitkauskas/m-flasher) — upstream bootloader installation, backup, restore and ROM download options.
- [FM1 development wiki](https://github.com/fm1-dev/wiki/blob/master/docs/Recovery.md) — independent hardware recovery / USB_KEY documentation; verify exact hardware and instructions before connecting.
