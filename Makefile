# SPDX-License-Identifier: GPL-3.0-only
TOOLCHAIN ?= toolchain
CC_FM1 := $(TOOLCHAIN)/bin/clang
LD_FM1 := $(TOOLCHAIN)/bin/ld.lld
OBJCOPY := $(TOOLCHAIN)/bin/llvm-objcopy
HOSTCC ?= cc
CFLAGS_FM1 := -target pi32v2 -mcpu=r3 -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -Wall -Wno-unused-function -Ivendor -Iprobe -Ibuild
.PHONY: all test cross clean
all: test cross
test: build/test_reader
	./build/test_reader
build/test_reader: tests/test_reader.c probe/reader.h vendor/usb_storage_fat.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O1 -g -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer -Ivendor -Iprobe $< -o $@

cross: build/artifact/mashina-loader-ram.bin build/artifact/LOADER/PROBE.BIN
	python3 tools/check_elf.py build/probe.elf build/artifact/mashina-loader-ram.bin 0x01c30000 0x01c48000
	python3 tools/check_elf.py build/fixture.elf build/fixture.raw 0x01c50000 0x01c50800
	cp docs/TESTING.md build/artifact/READ-ME-FIRST.md
	(cd build/artifact && sha256sum mashina-loader-ram.bin LOADER/PROBE.BIN > SHA256SUMS)

build/fixture.o: probe/fixture.c
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -c $< -o $@
build/fixture.elf: build/fixture.o probe/fixture.ld
	$(LD_FM1) --gc-sections -T probe/fixture.ld -o $@ $<
build/fixture.raw: build/fixture.elf
	$(OBJCOPY) -O binary -j .text $< $@
build/fixture.stamp: build/fixture.raw tools/make_fixture.py
	python3 tools/make_fixture.py build/fixture.raw build/artifact/LOADER/PROBE.BIN build/fixture_expected.h
	touch $@
build/artifact/LOADER/PROBE.BIN build/fixture_expected.h: build/fixture.stamp
	@test -s $@
build/probe.o: probe/main.c probe/reader.h $(wildcard vendor/*) build/fixture_expected.h
	$(CC_FM1) $(CFLAGS_FM1) -c $< -o $@
build/start.o: probe/start.S
	mkdir -p build
	$(CC_FM1) -target pi32v2 -mcpu=r3 -c $< -o $@
build/libc.o: probe/mini_libc.c
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -c $< -o $@
build/probe.elf: build/start.o build/probe.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/probe.map -o $@ $(filter %.o,$^)
build/artifact/mashina-loader-ram.bin: build/probe.elf
	mkdir -p build/artifact
	$(OBJCOPY) -O binary -j .text $< $@
clean:
	rm -rf build

# Phase 2: same phase2/usb_bootstrap.c as the measured boot candidate,
# embedded in the nonpersistent Phase 1 hardware harness.
.PHONY: phase2-ram
phase2-ram: build/phase2-artifact/mashina-loader-phase2-ram.bin build/phase2-artifact/LOADER/LOADER.BIN
	python3 tools/check_elf.py build/phase2-ram.elf build/phase2-artifact/mashina-loader-phase2-ram.bin 0x01c30000 0x01c48000
	python3 tools/check_elf.py build/phase2-fixture.elf build/phase2-fixture.raw 0x01c28000 0x01c30000
	cp docs/TESTING_PHASE2.md build/phase2-artifact/READ-ME-FIRST.md
	(cd build/phase2-artifact && sha256sum mashina-loader-phase2-ram.bin LOADER/LOADER.BIN > SHA256SUMS)
build/phase2-fixture.o: probe/phase2_fixture.c
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -c $< -o $@
build/phase2-fixture.elf: build/phase2-fixture.o probe/phase2_fixture.ld
	$(LD_FM1) --gc-sections -T probe/phase2_fixture.ld -o $@ $<
build/phase2-fixture.raw: build/phase2-fixture.elf
	$(OBJCOPY) -O binary -j .text $< $@
build/phase2-fixture.stamp: build/phase2-fixture.raw tools/make_phase2_fixture.py
	python3 tools/make_phase2_fixture.py build/phase2-fixture.raw build/phase2-artifact/LOADER/LOADER.BIN build/phase2_fixture_expected.h
	touch $@
build/phase2-artifact/LOADER/LOADER.BIN build/phase2_fixture_expected.h: build/phase2-fixture.stamp
	@test -s $@
build/phase2-probe.o: probe/main.c $(wildcard vendor/*) build/phase2_fixture_expected.h
	$(CC_FM1) $(CFLAGS_FM1) -DPHASE2_RAM=1 -c $< -o $@
build/phase2-bootstrap.o: phase2/usb_bootstrap.c probe/reader.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Oz -flto=full -c $< -o $@
build/phase2-ram.elf: build/start.o build/phase2-probe.o build/phase2-bootstrap.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase2-ram.map -o $@ $(filter %.o,$^)
build/phase2-artifact/mashina-loader-phase2-ram.bin: build/phase2-ram.elf
	mkdir -p build/phase2-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# Phase 3: portable, bounded FWSC reader shared by host tests and FM1 RAM probe.
.PHONY: phase3-test phase3-ram
phase3-test: build/fwsc-info build/device-test
	python3 tests/test_fwsc.py ./build/fwsc-info
	python3 tests/test_fwsc_app.py ./build/fwsc-info
	python3 tests/test_device.py ./build/device-test
build/fwsc-info: tools/fwsc_info.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase3 tools/fwsc_info.c phase3/fwsc.c -o $@
phase3-ram: build/phase3-artifact/mashina-loader-phase3-ram.bin
	python3 tools/check_elf.py build/phase3-ram.elf build/phase3-artifact/mashina-loader-phase3-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE3.md build/phase3-artifact/READ-ME-FIRST.md
	(cd build/phase3-artifact && sha256sum mashina-loader-phase3-ram.bin > SHA256SUMS)
build/phase3-fwsc.o: phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -c $< -o $@
build/phase3-probe.o: probe/main.c probe/reader.h phase3/fwsc.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DPHASE3_RAM=1 -c $< -o $@
build/phase3-ram.elf: build/start.o build/phase3-probe.o build/phase3-fwsc.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase3-ram.map -o $@ $(filter %.o,$^)
build/phase3-artifact/mashina-loader-phase3-ram.bin: build/phase3-ram.elf
	mkdir -p build/phase3-artifact
	$(OBJCOPY) -O binary -j .text $< $@

.PHONY: phase3b-ram
phase3b-ram: build/phase3b-artifact/mashina-loader-phase3b-ram.bin
	python3 tools/check_elf.py build/phase3b-ram.elf build/phase3b-artifact/mashina-loader-phase3b-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE3B.md build/phase3b-artifact/READ-ME-FIRST.md
	(cd build/phase3b-artifact && sha256sum mashina-loader-phase3b-ram.bin > SHA256SUMS)
build/phase3b-probe.o: probe/main.c probe/reader.h phase3/fwsc.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -c $< -o $@
build/phase3b-ram.elf: build/start.o build/phase3b-probe.o build/phase3-fwsc.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase3b-ram.map -o $@ $(filter %.o,$^)
build/phase3b-artifact/mashina-loader-phase3b-ram.bin: build/phase3b-ram.elf
	mkdir -p build/phase3b-artifact
	$(OBJCOPY) -O binary -j .text $< $@

build/device-test: tests/test_device.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase3 tests/test_device.c phase3/fwsc.c -o $@

.PHONY: phase3c-ram
phase3c-ram: build/phase3c-artifact/mashina-loader-phase3c-ram.bin
	python3 tools/check_elf.py build/phase3c-ram.elf build/phase3c-artifact/mashina-loader-phase3c-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE3C.md build/phase3c-artifact/READ-ME-FIRST.md
	(cd build/phase3c-artifact && sha256sum mashina-loader-phase3c-ram.bin > SHA256SUMS)
build/phase3-device.o: phase3/device_read.c phase3/device_read.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -c $< -o $@
build/phase3c-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -c $< -o $@
build/phase3c-ram.elf: build/start.o build/phase3c-probe.o build/phase3-fwsc.o build/phase3-device.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase3c-ram.map -o $@ $(filter %.o,$^)
build/phase3c-artifact/mashina-loader-phase3c-ram.bin: build/phase3c-ram.elf
	mkdir -p build/phase3c-artifact
	$(OBJCOPY) -O binary -j .text $< $@

.PHONY: phase4-test phase4a-ram
phase4-test: build/plan-test
	python3 tests/test_plan.py ./build/plan-test
build/plan-test: tests/test_plan.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase3 tests/test_plan.c phase3/fwsc.c -o $@
phase4a-ram: build/phase4a-artifact/mashina-loader-phase4a-ram.bin
	python3 tools/check_elf.py build/phase4a-ram.elf build/phase4a-artifact/mashina-loader-phase4a-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE4A.md build/phase4a-artifact/READ-ME-FIRST.md
	(cd build/phase4a-artifact && sha256sum mashina-loader-phase4a-ram.bin > SHA256SUMS)
build/phase4a-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -c $< -o $@
build/phase4a-ram.elf: build/start.o build/phase4a-probe.o build/phase3-fwsc.o build/phase3-device.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase4a-ram.map -o $@ $(filter %.o,$^)
build/phase4a-artifact/mashina-loader-phase4a-ram.bin: build/phase4a-ram.elf
	mkdir -p build/phase4a-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P4b is a separate, explicitly experimental write-enabled RAM binary.
.PHONY: phase4b-test phase4b-writer-check phase4b-ram
phase4b-test: build/install-test
	./build/install-test
build/install-test: tests/test_install.c phase4/install.c phase4/install.h phase4/sha256.c phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase3 -Iphase4 tests/test_install.c phase4/install.c phase4/sha256.c -o $@
phase4b-writer-check: build/phase4b-writer-check/mashina-loader-phase4b-write-DO-NOT-RUN.bin
	python3 tools/check_elf.py build/phase4b-ram.elf build/phase4b-writer-check/mashina-loader-phase4b-write-DO-NOT-RUN.bin 0x01c30000 0x01c48000
build/phase4b-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase4b-device.o: phase3/device_read.c phase3/device_read.h phase4/install.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase4b-install.o: phase4/install.c phase4/install.h phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -c $< -o $@
build/phase4b-sha256.o: phase4/sha256.c phase4/sha256.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase4 -c $< -o $@
build/phase4b-ram.elf: build/start.o build/phase4b-probe.o build/phase3-fwsc.o build/phase4b-device.o build/phase4b-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase4b-ram.map -o $@ $(filter %.o,$^)
build/phase4b-writer-check/mashina-loader-phase4b-write-DO-NOT-RUN.bin: build/phase4b-ram.elf
	mkdir -p build/phase4b-writer-check
	$(OBJCOPY) -O binary -j .text $< $@

# Release only the non-writing preflight probe pending app-independent recovery.
phase4b-ram: build/phase4b-preflight-artifact/mashina-loader-phase4b-preflight-ram.bin
	python3 tools/check_elf.py build/phase4b-preflight.elf build/phase4b-preflight-artifact/mashina-loader-phase4b-preflight-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE4B.md build/phase4b-preflight-artifact/READ-ME-FIRST.md
	(cd build/phase4b-preflight-artifact && sha256sum mashina-loader-phase4b-preflight-ram.bin > SHA256SUMS)
build/phase4b-preflight-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_PREFLIGHT_ONLY=1 -DML_DEVICE_STATUS=1 -c $< -o $@
build/phase4b-preflight-device.o: phase3/device_read.c phase3/device_read.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_DEVICE_STATUS=1 -c $< -o $@
build/phase4b-preflight.elf: build/start.o build/phase4b-preflight-probe.o build/phase3-fwsc.o build/phase4b-preflight-device.o build/phase4b-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase4b-preflight.map -o $@ $(filter %.o,$^)
build/phase4b-preflight-artifact/mashina-loader-phase4b-preflight-ram.bin: build/phase4b-preflight.elf
	mkdir -p build/phase4b-preflight-artifact
	$(OBJCOPY) -O binary -j .text $< $@

.PHONY: phase4c-ram
phase4c-ram: build/phase4c-artifact/mashina-loader-phase4c-one-sector-ram.bin
	python3 tools/check_elf.py build/phase4c.elf build/phase4c-artifact/mashina-loader-phase4c-one-sector-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE4C.md build/phase4c-artifact/READ-ME-FIRST.md
	(cd build/phase4c-artifact && sha256sum mashina-loader-phase4c-one-sector-ram.bin > SHA256SUMS)
build/phase4c-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_ONE_SECTOR=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase4c-device.o: phase3/device_read.c phase3/device_read.h phase4/install.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_DEVICE_WRITE=1 -DML_DEVICE_ONE_SECTOR=1 -c $< -o $@
build/phase4c.elf: build/start.o build/phase4c-probe.o build/phase3-fwsc.o build/phase4c-device.o build/phase4b-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase4c.map -o $@ $(filter %.o,$^)
build/phase4c-artifact/mashina-loader-phase4c-one-sector-ram.bin: build/phase4c.elf
	mkdir -p build/phase4c-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P4d: explicitly named, experimental HYBRID-only full app install, never a
# permanent bootloader image. The driver used in the compile-only writer is
# independently range checked; no ML_DEVICE_ONE_SECTOR for this target.
.PHONY: phase4d-ram
phase4d-ram: build/phase4d-artifact/mashina-loader-phase4d-hybrid-install-ram.bin
	python3 tools/check_elf.py build/phase4d.elf build/phase4d-artifact/mashina-loader-phase4d-hybrid-install-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE4D.md build/phase4d-artifact/READ-ME-FIRST.md
	(cd build/phase4d-artifact && sha256sum mashina-loader-phase4d-hybrid-install-ram.bin > SHA256SUMS)
build/phase4d-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase4d.elf: build/start.o build/phase4d-probe.o build/phase3-fwsc.o build/phase4b-device.o build/phase4b-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase4d.map -o $@ $(filter %.o,$^)
build/phase4d-artifact/mashina-loader-phase4d-hybrid-install-ram.bin: build/phase4d.elf
	mkdir -p build/phase4d-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P5a: separate HYBRID -> MASHINA v1.1 layout transition, no boot writes.
.PHONY: phase5a-test phase5a-ram
phase5a-test: build/plan-mashina-test build/install-mashina-test
	python3 tests/test_plan_mashina.py ./build/plan-mashina-test
	./build/install-mashina-test
build/plan-mashina-test: tests/test_plan.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -Iphase3 tests/test_plan.c phase3/fwsc.c -o $@
build/install-mashina-test: tests/test_install.c phase4/install.c phase4/install.h phase4/sha256.c phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -Iphase3 -Iphase4 tests/test_install.c phase4/install.c phase4/sha256.c -o $@
phase5a-ram: build/phase5a-artifact/mashina-loader-phase5a-mashina-install-ram.bin
	python3 tools/check_elf.py build/phase5a.elf build/phase5a-artifact/mashina-loader-phase5a-mashina-install-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE5A.md build/phase5a-artifact/READ-ME-FIRST.md
	(cd build/phase5a-artifact && sha256sum mashina-loader-phase5a-mashina-install-ram.bin > SHA256SUMS)
build/phase5a-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase5a-fwsc.o: phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DML_MASHINA_TRANSITION=1 -c $< -o $@
build/phase5a-device.o: phase3/device_read.c phase3/device_read.h phase3/fwsc.h phase4/install.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase5a-install.o: phase4/install.c phase4/install.h phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -c $< -o $@
build/phase5a.elf: build/start.o build/phase5a-probe.o build/phase5a-fwsc.o build/phase5a-device.o build/phase5a-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase5a.map -o $@ $(filter %.o,$^)
build/phase5a-artifact/mashina-loader-phase5a-mashina-install-ram.bin: build/phase5a.elf
	mkdir -p build/phase5a-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P5b: explicitly destructive HYBRID -> MASHINA v1.1 flat-project clean pool.
.PHONY: phase5b-test phase5b-ram
phase5b-test: build/plan-mashina-clean-test build/install-mashina-clean-test
	python3 tests/test_plan_mashina.py ./build/plan-mashina-clean-test --clean-pool
	./build/install-mashina-clean-test
build/plan-mashina-clean-test: tests/test_plan.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -Iphase3 tests/test_plan.c phase3/fwsc.c -o $@
build/install-mashina-clean-test: tests/test_install.c phase4/install.c phase4/install.h phase4/sha256.c phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -Iphase3 -Iphase4 tests/test_install.c phase4/install.c phase4/sha256.c -o $@
phase5b-ram: build/phase5b-artifact/mashina-loader-phase5b-mashina-clean-install-ram.bin
	python3 tools/check_elf.py build/phase5b.elf build/phase5b-artifact/mashina-loader-phase5b-mashina-clean-install-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE5B.md build/phase5b-artifact/READ-ME-FIRST.md
	(cd build/phase5b-artifact && sha256sum mashina-loader-phase5b-mashina-clean-install-ram.bin > SHA256SUMS)
build/phase5b-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase5b-fwsc.o: phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -c $< -o $@
build/phase5b-device.o: phase3/device_read.c phase3/device_read.h phase3/fwsc.h phase4/install.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase5b-install.o: phase4/install.c phase4/install.h phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -c $< -o $@
build/phase5b.elf: build/start.o build/phase5b-probe.o build/phase5b-fwsc.o build/phase5b-device.o build/phase5b-install.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase5b.map -o $@ $(filter %.o,$^)
build/phase5b-artifact/mashina-loader-phase5b-mashina-clean-install-ram.bin: build/phase5b.elf
	mkdir -p build/phase5b-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P6b: isolated MASHINA v1.1 -> exact official SUM-1 v0.8.11 release.
.PHONY: phase6b-test phase6b-ram
phase6b-test: build/plan-sum1-test build/install-sum1-test build/release-hash-test
	python3 tests/test_plan_sum1.py ./build/plan-sum1-test
	./build/install-sum1-test
	./build/release-hash-test
build/plan-sum1-test: tests/test_plan.c phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_SUM1_TRANSITION=1 -Iphase3 tests/test_plan.c phase3/fwsc.c -o $@
build/install-sum1-test: tests/test_install.c phase4/install.c phase4/install.h phase4/sha256.c phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_SUM1_TRANSITION=1 -Iphase3 -Iphase4 tests/test_install.c phase4/install.c phase4/sha256.c -o $@
phase6b-ram: build/phase6b-artifact/mashina-loader-phase6b-sum1-install-ram.bin
	python3 tools/check_elf.py build/phase6b.elf build/phase6b-artifact/mashina-loader-phase6b-sum1-install-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_PHASE6B.md build/phase6b-artifact/READ-ME-FIRST.md
	(cd build/phase6b-artifact && sha256sum mashina-loader-phase6b-sum1-install-ram.bin > SHA256SUMS)
build/phase6b-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h phase6/sum1_release.h phase4/sha256.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -Iphase6 -DML_SUM1_TRANSITION=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase6b-fwsc.o: phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DML_SUM1_TRANSITION=1 -c $< -o $@
build/phase6b-device.o: phase3/device_read.c phase3/device_read.h phase3/fwsc.h phase4/install.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_SUM1_TRANSITION=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase6b-install.o: phase4/install.c phase4/install.h phase4/sha256.h phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -Iphase4 -DML_SUM1_TRANSITION=1 -c $< -o $@
build/phase6b.elf: build/start.o build/phase6b-probe.o build/phase6b-fwsc.o build/phase6b-device.o build/phase6b-install.o build/phase6b-release.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase6b.map -o $@ $(filter %.o,$^)
build/phase6b-artifact/mashina-loader-phase6b-sum1-install-ram.bin: build/phase6b.elf
	mkdir -p build/phase6b-artifact
	$(OBJCOPY) -O binary -j .text $< $@
build/phase6b-release.o: phase6/sum1_release.c phase6/sum1_release.h phase4/sha256.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase4 -Iphase6 -c $< -o $@
build/release-hash-test: tests/test_release_hash.c phase6/sum1_release.c phase6/sum1_release.h phase4/sha256.c phase4/sha256.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase4 -Iphase6 tests/test_release_hash.c phase6/sum1_release.c phase4/sha256.c -o $@

# Standard package-metadata driven FM-1 installer: no firmware-specific profile.
.PHONY: phase7a-test phase7a-ram
phase7a-test: build/standard-test
	python3 tests/test_standard.py ./build/standard-test
build/standard-test: tests/test_standard.c phase7/standard.c phase7/standard.h phase3/fwsc.c phase3/fwsc.h phase4/install.c phase4/install.h phase4/sha256.c phase4/sha256.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_STANDARD_INSTALL=1 -Iphase3 -Iphase4 -Iphase7 tests/test_standard.c phase7/standard.c phase3/fwsc.c phase4/install.c phase4/sha256.c -o $@
phase7a-ram: build/phase7a-artifact/mashina-loader-standard-ram.bin
	python3 tools/check_elf.py build/phase7a.elf build/phase7a-artifact/mashina-loader-standard-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_STANDARD.md build/phase7a-artifact/READ-ME-FIRST.md
	(cd build/phase7a-artifact && sha256sum mashina-loader-standard-ram.bin > SHA256SUMS)
STD_FLAGS := -DML_STANDARD_INSTALL=1 -Iphase3 -Iphase4 -Iphase7
build/phase7a-probe.o: probe/main.c probe/reader.h phase3/fwsc.h phase3/device_read.h phase4/install.h phase7/standard.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase7a-fwsc.o: phase3/fwsc.c phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@
build/phase7a-device.o: phase3/device_read.c phase3/device_read.h phase3/fwsc.h phase4/install.h phase7/standard.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase7a-install.o: phase4/install.c phase4/install.h phase4/sha256.h phase3/fwsc.h phase7/standard.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@
build/phase7a-standard.o: phase7/standard.c phase7/standard.h phase3/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@
build/phase7a.elf: build/start.o build/phase7a-probe.o build/phase7a-fwsc.o build/phase7a-device.o build/phase7a-install.o build/phase7a-standard.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase7a.map -o $@ $(filter %.o,$^)
build/phase7a-artifact/mashina-loader-standard-ram.bin: build/phase7a.elf
	mkdir -p build/phase7a-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# P7b: standard engine with native VFAT .fwsc file selection.
.PHONY: phase7b-test phase7b-ram
phase7b-test: build/browser-test
	./build/browser-test
build/browser-test: tests/test_browser.c probe/browser.h probe/reader.h vendor/usb_storage_fat.h phase3/device_read.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined -fno-sanitize-recover=all -Ivendor -Iprobe tests/test_browser.c -o $@
phase7b-ram: build/phase7b-artifact/mashina-loader-browser-ram.bin
	python3 tools/check_elf.py build/phase7b.elf build/phase7b-artifact/mashina-loader-browser-ram.bin 0x01c30000 0x01c48000
	cp docs/TESTING_BROWSER.md build/phase7b-artifact/READ-ME-FIRST.md
	(cd build/phase7b-artifact && sha256sum mashina-loader-browser-ram.bin > SHA256SUMS)
build/phase7b-probe.o: probe/main.c probe/reader.h probe/browser.h phase3/fwsc.h phase3/device_read.h phase4/install.h phase7/standard.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -DML_FWSC_BROWSER=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase7b.elf: build/start.o build/phase7b-probe.o build/phase7a-fwsc.o build/phase7a-device.o build/phase7a-install.o build/phase7a-standard.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase7b.map -o $@ $(filter %.o,$^)
build/phase7b-artifact/mashina-loader-browser-ram.bin: build/phase7b.elf
	mkdir -p build/phase7b-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# Phase 8: execute the real installer directly from a trusted USB APP1 image.
# The harness occupies separate RAM above the complete application slot;
# no bootloader or firmware write occurs until the installer's own gates.
.PHONY: phase8-test phase8-ram
phase8-test: build/app-chain-test
	./build/app-chain-test
	python3 tests/test_app_wrap.py
build/app-chain-test: tests/test_app_chain.c phase8/app_chain.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Iphase8 tests/test_app_chain.c -o $@
phase8-ram: build/phase8-artifact/mashina-loader-usb-bootstrap-ram.bin build/phase8-artifact/LOADER/LOADER.BIN
	python3 tools/check_elf.py build/phase8-chain.elf build/phase8-artifact/mashina-loader-usb-bootstrap-ram.bin 0x01c48000 0x01c58000
	python3 tools/check_elf.py build/phase8-app.elf build/phase8-app.raw 0x01c30000 0x01c48000
	cp docs/TESTING_USB_CHAIN.md build/phase8-artifact/READ-ME-FIRST.md
	(cd build/phase8-artifact && sha256sum mashina-loader-usb-bootstrap-ram.bin LOADER/LOADER.BIN > SHA256SUMS)
build/phase8-app.o: probe/main.c probe/reader.h probe/browser.h phase3/fwsc.h phase3/device_read.h phase4/install.h phase7/standard.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -DML_FWSC_BROWSER=1 -DML_USB_APP_START=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase8-app.elf: build/start.o build/phase8-app.o build/phase7a-fwsc.o build/phase7a-device.o build/phase7a-install.o build/phase7a-standard.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase8-app.map -o $@ $(filter %.o,$^)
build/phase8-app.raw: build/phase8-app.elf
	$(OBJCOPY) -O binary -j .text $< $@
build/phase8-app.stamp: build/phase8-app.raw tools/make_loader_app.py tools/check_elf.py
	python3 tools/check_elf.py build/phase8-app.elf build/phase8-app.raw 0x01c30000 0x01c48000
	python3 tools/make_loader_app.py build/phase8-app.raw build/phase8-artifact/LOADER/LOADER.BIN build/app_expected.h
	touch $@
build/phase8-artifact/LOADER/LOADER.BIN build/app_expected.h: build/phase8-app.stamp
	@test -s $@
build/phase8-usb.o: phase2/usb_bootstrap.c phase8/app_chain.h probe/reader.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Oz -flto=full -DML_USB_INSTALLER_BOOT=1 -c $< -o $@
build/phase8-chain.o: probe/main.c phase8/app_chain.h phase4/sha256.h build/app_expected.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase8 -Iphase4 -DPHASE2_RAM=1 -DML_USB_APP_CHAIN=1 -c $< -o $@
build/phase8-chain.elf: build/start.o build/phase8-chain.o build/phase8-usb.o build/phase4b-sha256.o build/libc.o probe/chain.ld
	$(LD_FM1) --gc-sections -T probe/chain.ld -Map build/phase8-chain.map -o $@ $(filter %.o,$^)
build/phase8-artifact/mashina-loader-usb-bootstrap-ram.bin: build/phase8-chain.elf
	mkdir -p build/phase8-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# Phase 9A: physically verify USB backup creation before integrating the
# writer into the standard firmware installer. No NOR write symbols linked.
.PHONY: phase9a-test phase9a-ram
phase9a-test: build/raw-backup-test
	./build/raw-backup-test
build/raw-backup-test: tests/test_raw_backup.c phase9/backup.h phase9/session.h probe/reader.h vendor/usb_storage_fat.h vendor/usb_storage_write.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined -fno-sanitize-recover=all -Ivendor -Iprobe -Iphase9 $< -o $@
phase9a-ram: build/phase9a-artifact/mashina-loader-phase9a-backup-ram.bin
	python3 tools/check_elf.py build/phase9a.elf build/phase9a-artifact/mashina-loader-phase9a-backup-ram.bin 0x01c30000 0x01c48000
	test -s build/phase9a.map
	! grep -E 'ml_device_(arm|erase|program|disarm)' build/phase9a.map
	cp docs/TESTING_USB_BACKUP.md build/phase9a-artifact/READ-ME-FIRST.md
	(cd build/phase9a-artifact && sha256sum mashina-loader-phase9a-backup-ram.bin > SHA256SUMS)
build/phase9a-probe.o: probe/main.c phase9/backup.h probe/reader.h phase3/device_read.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase9 -Iphase3 -DML_USB_BACKUP_TEST=1 -DML_STANDARD_INSTALL=1 -c $< -o $@
build/phase9a-device.o: phase3/device_read.c phase3/device_read.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase3 -DML_STANDARD_INSTALL=1 -c $< -o $@
build/phase9a.elf: build/start.o build/phase9a-probe.o build/phase9a-device.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase9a.map -o $@ $(filter %.o,$^)
build/phase9a-artifact/mashina-loader-phase9a-backup-ram.bin: build/phase9a.elf
	mkdir -p build/phase9a-artifact
	$(OBJCOPY) -O binary -j .text $< $@

# Phase 9B: same verified APP1 chain, standard installer with automatic
# recovery backup. Keep the manual-backup P8 and backup-only P9A targets.
.PHONY: phase9b-ram
phase9b-ram: build/phase9b-artifact/mashina-loader-p9b-usb-bootstrap-ram.bin build/phase9b-artifact/LOADER/LOADER.BIN
	python3 tools/check_elf.py build/phase9b-chain.elf build/phase9b-artifact/mashina-loader-p9b-usb-bootstrap-ram.bin 0x01c48000 0x01c58000
	python3 tools/check_elf.py build/phase9b-app.elf build/phase9b-app.raw 0x01c30000 0x01c48000
	cp docs/TESTING_AUTO_BACKUP_INSTALL.md build/phase9b-artifact/READ-ME-FIRST.md
	(cd build/phase9b-artifact && sha256sum mashina-loader-p9b-usb-bootstrap-ram.bin LOADER/LOADER.BIN > SHA256SUMS)
build/phase9b-app.o: probe/main.c probe/reader.h probe/browser.h phase9/backup.h phase9/session.h phase3/fwsc.h phase3/device_read.h phase4/install.h phase7/standard.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -Iphase9 -DML_USB_AUTO_BACKUP=1 -DML_FWSC_BROWSER=1 -DML_USB_APP_START=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@
build/phase9b-app.elf: build/start.o build/phase9b-app.o build/phase7a-fwsc.o build/phase7a-device.o build/phase7a-install.o build/phase7a-standard.o build/phase4b-sha256.o build/libc.o probe/probe.ld
	$(LD_FM1) --gc-sections -T probe/probe.ld -Map build/phase9b-app.map -o $@ $(filter %.o,$^)
build/phase9b-app.raw: build/phase9b-app.elf
	$(OBJCOPY) -O binary -j .text $< $@
build/phase9b-app.stamp: build/phase9b-app.raw tools/make_loader_app.py tools/check_elf.py
	python3 tools/check_elf.py build/phase9b-app.elf build/phase9b-app.raw 0x01c30000 0x01c48000
	python3 tools/make_loader_app.py build/phase9b-app.raw build/phase9b-artifact/LOADER/LOADER.BIN build/p9b_app_expected.h
	touch $@
build/phase9b-artifact/LOADER/LOADER.BIN build/p9b_app_expected.h: build/phase9b-app.stamp
	@test -s $@
build/phase9b-chain.o: probe/main.c phase8/app_chain.h phase4/sha256.h build/p9b_app_expected.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Iphase8 -Iphase4 -DPHASE2_RAM=1 -DML_USB_APP_CHAIN=1 -DML_USB_AUTO_CHAIN=1 -c $< -o $@
build/phase9b-chain.elf: build/start.o build/phase9b-chain.o build/phase8-usb.o build/phase4b-sha256.o build/libc.o probe/chain.ld
	$(LD_FM1) --gc-sections -T probe/chain.ld -Map build/phase9b-chain.map -o $@ $(filter %.o,$^)
build/phase9b-artifact/mashina-loader-p9b-usb-bootstrap-ram.bin: build/phase9b-chain.elf
	mkdir -p build/phase9b-artifact
	$(OBJCOPY) -O binary -j .text $< $@
