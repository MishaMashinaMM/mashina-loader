# MASHINA LOADER — everyday use

## Prepare your USB stick

A populated FAT32 USB stick looks like this (firmware names are examples):

```
USB root/
  LOADER/
    LOADER.BIN
    BACK0001.BIN   (created automatically; may not exist yet)
  FIRMWARE/
    my-synth.fwsc
    my-sampler.fwsc
```

Use the trusted LOADER.BIN supplied with the resident release. No renaming of FWSC files is needed. Keep at least 16 MiB free as practical headroom. The automatic backup needs a contiguous 1 MiB run of free clusters and a free directory entry. If allocation fails, save the stick's contents safely and use another FAT32 stick or reformat and copy them back. Keep important backups elsewhere too.

## Change firmware without a PC

1. Switch FM1 off. Connect the powered OTG adapter and prepared stick.
2. Press and hold PLAY while switching FM1 on. **Release PLAY when the recovery menu appears.**
3. Highlight **USB STICK**, briefly press and release PLAY. The firmware browser appears. SELECT scrolls; OCT− and OCT+ are alternatives. More names load as you scroll; there is no fixed 32-file limit.
4. Highlight the wanted firmware. Press and release PLAY once. The loader verifies package/device compatibility, plans sectors, and creates or reuses a verified numbered raw backup in this session. Wait for **BACKUP MATCH OK**. No FM1 flash changes occur before a separate confirmation.
5. Review the selected package, counts, warnings and backup filename. To install, briefly press and release PLAY again within 120 seconds. To cancel and choose another package, briefly press OCT− or OCT+. A 120-second timeout also returns to the browser. The file selection is not an install confirmation.
6. Wait for **INSTALL OK**. Do not switch off or unplug powered OTG during write or backup verification. If INSTALL STOPPED or another write/verification failure appears, preserve power and report the exact message; do not blindly reboot.
7. Switch FM1 off, disconnect OTG, then switch it on normally. The new firmware starts. The same PLAY-at-startup method works independently of the installed musical firmware.

The resident bootloader and unit reserve are excluded from a normal FWSC installation; the menu remains available after a compatible install. Automatic backup files are full raw flash snapshots, not application-specific project exports. They are never silently deleted or overwritten. Musical presets/samples/projects may be overwritten by a package or initialized by the new firmware; export what matters before switching. A raw backup may be restored from PC with M-Flasher when appropriate. This version does **not** restore arbitrary raw BIN backups from USB.

## Recovery buttons

| Action | How |
|---|---|
| Boot installed app | Normal power-on; or BOOT APP in recovery menu |
| USB firmware selection | Hold PLAY while switching on, release, select USB STICK |
| Computer download mode | With the PC data cable already connected, hold REC while switching on, then release after about two seconds. A blank screen is expected before M-Flasher takes over. Alternatively choose DOWNLOAD MODE in the PLAY-at-startup menu |
| Recovery menu MIDI mode | Select MIDI MODE; the upstream function is retained, but has not been physically retested on this derivative |

No stick or missing LOADER.BIN yields USB LOAD ERROR. A corrupt APP1 image fails validation (e.g. BAD LOADER.BIN). Return to BOOT APP or restart and use a valid stick. A successful checksum is not authentication: use only the trusted release file. Normal firmware updates that replace the bootloader itself could remove standalone USB access; reinstall the resident bootloader if appropriate using the one-time procedure.

## Compatibility

Old flash chip `856014` passed physical tests with both original bootloaders and the resident derivative. New flash chip `B36014` support is enabled in the standard installer but awaits physical tests. The loader uses package metadata and physical checks, not a list of MASHINA firmware names. Not every possible FWSC layout or package is supported; unsupported cases are rejected rather than executed or forcibly installed. Check that the firmware itself supports your flash chip.

See [one-time installation](INSTALLATION.md).
