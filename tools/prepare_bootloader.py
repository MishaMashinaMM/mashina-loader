#!/usr/bin/env python3
"""Patch ONLY a pinned upstream worktree for the FM1 resident build."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
up = Path(sys.argv[1]).resolve()
installer = sys.argv[2:] == ["--installer"]
if sys.argv[2:] and not installer:
    raise SystemExit("usage: prepare.py UPSTREAM [--installer]")
def replace_once(path, before, after):
    s = path.read_text()
    if s.count(before) != 1:
        raise SystemExit(f"Unexpected baseline in {path}: {before!r}")
    path.write_text(s.replace(before, after))
(up / "rust/src/sdboot.rs").write_bytes((root / ("src/bootloader/sdboot.rs" if installer else "archive/fixtures/sdboot.rs")).read_bytes())
replace_once(up / "rust/src/boot.rs", 'add(text!("SD CARD"), SD_CARD);', 'add(text!("USB STICK"), SD_CARD);')
# Stage 0 keep-list must not retain the new stage-1-only C entry.
replace_once(up / "Makefile",
    "sed -n '/ U _R/!s/^ *U /-u /p';",
    "sed -n '/ U _R/!s/^ *U /-u /p' | grep -v '^-u ml_usb_stage2$$$$';")
# Makefile template uses double expansion; the rule compiles the same C
# transport as the Phase 1 probe, with LLVM full LTO for the Rust link.
target = "build/$(1)/stage1.elf: build/$(1)/s1/mboot.o $$(RUST_CORE_lto) build/$(1)/stage0.syms build/$(1)/stage1.ld"
rule = """build/$(1)/usb-bootstrap.o: ../src/usb/usb_bootstrap.c ../src/usb/reader.h ../src/bootloader/app_chain.h $(wildcard ../vendor/*.h)
\t@mkdir -p $$(@D)
\t$(CLANG) -target pi32v2 -mcpu=r3 -Oz -flto=full -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -I../vendor -I../src/usb -c $$< -o $$@
"""
if installer:
    rule = rule.replace("-I../vendor", "-DML_USB_INSTALLER_BOOT=1 -I../vendor")
replace_once(up / "Makefile",target,rule+target+" build/$(1)/usb-bootstrap.o")
