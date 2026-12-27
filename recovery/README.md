# Boot-only recovery helper (experimental, not the normal FM1 loader)

The owner separately proved stock FM-1 recovery with the **unmodified** Seeed XIAO RP2040 FM-1 Transporter v0.1.0, ROM USB 4C4A:8057 and two identical full 1 MiB dumps on 2026-12-27. That upstream firmware deliberately refuses boot area writes. This dedicated RP2040 derivative is an independent fallback for restoring the original boot head from the owner's own two verified full backups, should a future bootloader test require it.

The pinned Transporter source is MIT-licensed, commit 14fd4dfe08b5afb403693142b07fcb21a95092ba (v0.1.0). The patch changes both existing range checks via their shared constants to [0, 0x4000), renames the write command to bsec, and identifies the special build in status. The application/data write command wsec is not accepted. The ordinary Transporter and the USB installer are unchanged.

The supplied CLI uses the pinned fm1t.py driver, pyserial and the existing verified wl82loader.bin (24,064 bytes, SHA256 d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376 from jl-uboot-tool commit adb3f18889e88ac512ce0a3c4d8cc3d3cb30696a). The normal mode is read-only. It refuses a nonmatching reference pair, a difference in any non-boot byte, inconsistent reads, wrong recovery variant, wrong device, an unrecognized flash part, or non-ROM mode. It writes only differing whole boot sectors, header sector last, with exact final full-chip verification. For destructive use, a separately agreed procedure and explicit confirmation are required. An interrupted recovery may require repeating the hardware ROM entry. Do not deliberately damage a bootloader just to test recovery.

This experimental fallback is limited to the owner's presently known old-chip FM1 recovery profile (key 980F, type 3, JEDEC 856014), reflecting the upstream tooling; it is not the standard FWSC loader's hardware policy. New-chip support in the standard installer remains enabled, but hardware untested.

## Physical result (2026-12-27)

Both the read-only gate and actual controlled restoration passed on the owner's old-chip FM1. The verified dedicated helper restored the stock bootloader from official m-bootloader using two same-unit pre-change reference dumps, wrote only the four boot sectors (header last), and reported BOOT RESTORE OK - FULL 1 MiB MATCH. MASHINA started normally. This is not a test of recovery after a power interruption and is not a validation on the new chip. The resident loader was subsequently independently validated; this helper is not required for regular USB installs. See [full test record](../docs/TESTING_RESIDENT_BOOT.md).

## First physical gate: READ ONLY

Install the separately named XIAO UF2 (not an FM1 image) while the FM1 is disconnected. Use precisely the previously validated wiring (D6 to green D+, D7 to white D-, actual ground to GND; red and shield disconnected). Use the normal hardware cold-entry sequence with the FM1 off initially and the COM console open and continuously drained. Verify UBOOT READY and run only the read-only default CLI against the two same-unit pre-boot reference backup files. Supply a fresh filename for the current snapshot. Expected result on the untouched stock-bootloader test unit: BOOT ALREADY MATCHES - NO FM1 FLASH WRITES. If any non-boot byte changed since the reference due to normal application operation, capture a new matching same-unit pair through the original Transporter in ROM mode and use that reference instead. Keep the original backup safe. No boot-sector write test is authorized until a separately agreed procedure.

Do not use this special UF2 for routine firmware installation. Keep the normal v0.1.0 UF2 too.

## Sources

- https://github.com/kurogedelic/FM-1-transporter/tree/14fd4dfe08b5afb403693142b07fcb21a95092ba
- https://github.com/fm1-dev/wiki/blob/master/docs/Recovery.md
