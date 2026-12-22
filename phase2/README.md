# Phase 2: measurement-only experiment

The Phase 1 physical test passed. The next gate is the **whole compressed** FM1 bootloader, not the standalone probe's raw byte count.

The workflow builds upstream m-bootloader at `6e6aeaa62cda3bcb8dc6487d684b00c6f480379f`, records baseline sizes, replaces only the SD module/menu entry with the tested USB transport and fixed FAT32 file reader, then repeats the upstream size checks. Normal boot, download mode, MIDI mode, and the existing recovery code are deliberately retained. The FM1-specific candidate accepts the proposed `/LOADER/LOADER.BIN` stage interface (max 32 KiB at 0x01c28000, STG2 + CRC16 + board and ABI bytes). This is an experimental checksum format, **not authentication**. It is not yet tested on hardware.

No bootloader or installer binary is exported by this job. Success would be a size result only, not a flash authorization. Failure might mean build integration or RAM limits rather than the compressed flash limit; inspect logs before drawing conclusions. Do not install the candidate. The next hardware test should run a verified RAM-only equivalent, using the same safe PC-to-powered-OTG procedure as Phase 1.
