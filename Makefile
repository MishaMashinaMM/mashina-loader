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
