> **Historical development record.** Old build commands and artifacts refer to the source at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0). These are not current installation instructions. See [current build instructions](../BUILDING.md).

# Phase 2: measurement-only experiment

The Phase 1 physical test passed. The next gate is the **whole compressed** FM1 bootloader, not the standalone probe's raw byte count.

The workflow builds upstream m-bootloader at `6e6aeaa62cda3bcb8dc6487d684b00c6f480379f`, records baseline sizes, replaces only the SD module/menu entry with the tested USB transport and fixed FAT32 file reader, then repeats the upstream size checks. Normal boot, download mode, MIDI mode, and the existing recovery code are deliberately retained. The FM1-specific candidate accepts the proposed `/LOADER/LOADER.BIN` stage interface (max 32 KiB at 0x01c28000, STG2 + CRC16 + board and ABI bytes). This is an experimental checksum format, **not authentication**. It is not yet tested on hardware.

No bootloader or installer binary is exported by this job. Success would be a size result only, not a flash authorization. Failure might mean build integration or RAM limits rather than the compressed flash limit; inspect logs before drawing conclusions. Do not install the candidate. The next hardware test should run a verified RAM-only equivalent, using the same safe PC-to-powered-OTG procedure as Phase 1.

## Measured result

The pinned full candidate passed the upstream size and RAM checks (Actions run 51053886490): stage 0: 2,776 B; packed stage 1: 12,906 B; combined payload: 15,682 B; limit: 16,112 B; slack: 430 B. The 17,932-byte unpacked stage 1 also passed the upstream RAM bounds checks. See [the result](https://github.com/MishaMashinaMM/mashina-loader/actions/runs/51053886490). Next: [RAM-only hardware test](TESTING_PHASE2.md) with the same C bootstrap and exact-allowlisted, maximum-size companion fixture (not the resident candidate).

The owner confirmed the expected max-size stage execution screen on physical FM1 (2026-12-22). The RAM bootstrap test passed; the permanent candidate has not been installed. See Phase 3a for read-only package inspection.

## Phase 8 update

The original P2 fixture result remains valid. `prepare.py upstream --installer` now measures the resident USB candidate that loads the actual FM1 APP1 installer at 0x01C30000, with the same 32 KiB transfer cap. The historical STG2 code remains available with no flag. No binary from the resident size job is distributed. See [Phase 8 test](TESTING_USB_CHAIN.md).
