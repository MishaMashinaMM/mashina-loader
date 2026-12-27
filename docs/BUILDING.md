# Building MASHINA LOADER (developers)

For installing or using a published version, use the [installation guide](INSTALLATION.md) and [user manual](USER_MANUAL.md). Artifacts built by CI are development candidates, not an automatic public release. Do not install an unverified candidate on hardware.

## Build and test

- `make test`: all portable host regression tests (FAT32, FWSC parsing, geometry/key, NOR planning and verified writes, browser, APP1 framing, raw USB backups, recovery, and retained historical safety regressions). Requires a C compiler, GNU Make and Python 3.
- `make loader TOOLCHAIN=/path/to/pi32v2-llvm`: builds the current USB installer and companion RAM bootstrap under `build/loader/`. `LOADER/LOADER.BIN` is the USB image; the RAM bootstrap is for developers using ROM download mode, not a bootloader.
- `make clean`: removes the build directory.
- [CI](../.github/workflows/ci.yml) builds the full resident bootloader and USB stage using pinned LLVM, Rust, Upkr and upstream m-bootloader. It compares the baseline stage-0 recovery code, checks the complete compressed payload fits the 16 KiB boot slot, verifies BANKCB and APP1 formats, and records SHA-256 and source provenance. Candidate boot files are not published as releases.
- [Recovery workflow](../.github/workflows/recovery.yml): builds the separate advanced XIAO hardware recovery tool and checks its restore plan. This is not a normal FM1 installation method.

## Source layout

| Path | Role |
|---|---|
| `src/bootloader/` | Upstream resident boot integration, USB-stage framing |
| `src/usb/` | USB host bootstrap and FAT32 reader |
| `src/firmware/` | FWSC parser and standard package-derived installer plan |
| `src/flash/` | Physical device checks, sector writes and verification |
| `src/backup/` | Verified USB backups and session state |
| `src/ui/` | FM1 installer startup, screens and firmware browser |
| `src/runtime/` | RAM entry, linker scripts and freestanding support |
| `vendor/` | Reused device drivers and notices |
| `tests/`, `tools/` | Regression tests and build helpers |
| `recovery/` | Separate hardware recovery tool |
| `archive/`, `docs/archive/` | Historical fixtures, specialized regression code and development records |

The v0.1.0 tag, published binaries and exact corresponding source archives remain immutable. Historical build targets and test recipes that produced older firmware-specific RAM probes are available at [v0.1.0](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0); they are not part of the current firmware-build menu. Historical compile-time branches in shared sources are retained so the production binary does not change during this layout-only cleanup. See [architecture history](archive/ARCHITECTURE_HISTORY.md), [hardware test record](TESTING_RESIDENT_BOOT.md), and [provenance](PROVENANCE.md).
