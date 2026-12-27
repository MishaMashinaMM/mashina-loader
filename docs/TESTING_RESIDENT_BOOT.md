# Phase 10 — resident USB boot and independent recovery

## Entry status

P9B hardware passed on the owner's old-chip (856014) FM1 with stock bootloader (2026-12-27, build ac016d5). Full raw backup creation, backup/confirmation flow and standard USB install have been physically tested; the owner reported successful destination firmware startup. New-chip (B36014) and m-bootloader hardware remain unverified; the standard RAM installer continues to enable both supported NOR IDs.

The pinned m-bootloader derivative's complete compressed boot image fits the original slot: [P9B resident size job](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/52092221167), 2,776 + 12,892 = 15,668 / 16,112 payload bytes, 444 spare. This is a size measurement, not a bootable release. The resident stage replaces the SD entry with a USB reader and loads the existing bounded APP1 stage from `LOADER/LOADER.BIN` into RAM; the installed musical application is not involved. Once the resident bootloader is installed and validated, routine compatible FWSC installs should need only the powered OTG stick. Initial installation of the resident loader is a separate PC-side operation.

## Gates, in order

1. **Independent recovery, before boot writes.** Identify the owner's exact hardware ROM-entry device and documented wiring/firmware; do not assume a particular RP2040 board or connector. Prove entry into mask-ROM download mode independent of the installed application and bootloader using the documented recovery hardware. Use read-only device/flash operations; capture and verify a fresh full same-unit backup and preserve it on the PC. Document the recovery procedure, including how the saved dump would restore the original bootloader and unit data. Do not deliberately corrupt flash to test entry. Leave another working FM1 unchanged.
2. **Baseline m-bootloader transition.** Only after the independent recovery gate and an explicit agreed test procedure, use the upstream documented bootloader installation path. Preserve the same-unit original stock backup and key/reserve. Verify bootloader identification, normal musical application boot, cold REC ROM download and a fresh reference dump. Check that the standard USB RAM installer works from the m-bootloader configuration as well.
3. **Resident candidate.** Review exact boot image, stage bounds, key preservation, fallback paths and ROM entry; authorize a separate named artifact only after the prior gates. Validate normal boot, cold ROM recovery, behavior with no stick or invalid/missing LOADER.BIN, and cold USB-to-RAM startup. Do not infer success from the size job.
4. **Standalone install.** From cold boot, open the USB firmware browser, create a verified numbered recovery backup, cancel/reselect and install a compatible FWSC with the existing P9B gates, then reboot into that firmware. Repeat USB entry independently of the musical firmware. Exercise new-chip hardware with an owner of that revision when available; retain explicit tested/untested status.

Keep the current physically tested P9B RAM artifact available. No bootloader replacement or experimental resident flashing is authorized by this document.

## Recovery references

- [M-Flasher](https://github.com/jvitkauskas/m-flasher) — upstream bootloader installation, backup, restore and ROM download options.
- [FM1 development wiki](https://github.com/fm1-dev/wiki/blob/master/docs/Recovery.md) — independent hardware recovery / USB_KEY documentation; verify exact hardware and instructions before connecting.
