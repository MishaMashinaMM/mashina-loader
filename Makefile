# SPDX-License-Identifier: GPL-3.0-only
TOOLCHAIN ?= toolchain
CC_FM1 := $(TOOLCHAIN)/bin/clang
LD_FM1 := $(TOOLCHAIN)/bin/ld.lld
OBJCOPY := $(TOOLCHAIN)/bin/llvm-objcopy
HOSTCC ?= cc
CFLAGS_FM1 := -target pi32v2 -mcpu=r3 -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -Wall -Wno-unused-function -Ivendor -Isrc/usb -Isrc/ui -Ibuild
STD_FLAGS := -DML_STANDARD_INSTALL=1 -Isrc/firmware -Isrc/flash

.PHONY: all test loader clean test-recovery test-reader test-firmware test-plan test-flash test-legacy-mashina test-legacy-mashina-clean test-legacy-sum1 test-standard test-browser test-chain test-backup
all: test loader

test: test-reader test-firmware test-plan test-flash test-legacy-mashina test-legacy-mashina-clean test-legacy-sum1 test-standard test-browser test-chain test-backup test-recovery

test-recovery:
	python3 -m unittest discover -s recovery -p 'test_*.py'

# Host regressions, including historical safety cases on shared parsers/writers.
test-reader: build/test_reader
	./build/test_reader

test-firmware: build/fwsc-info build/device-test
	python3 tests/test_fwsc.py ./build/fwsc-info
	python3 tests/test_fwsc_app.py ./build/fwsc-info
	python3 tests/test_device.py ./build/device-test

test-plan: build/plan-test
	python3 tests/test_plan.py ./build/plan-test

test-flash: build/install-test
	./build/install-test

test-legacy-mashina: build/plan-mashina-test build/install-mashina-test
	python3 tests/test_plan_mashina.py ./build/plan-mashina-test
	./build/install-mashina-test

test-legacy-mashina-clean: build/plan-mashina-clean-test build/install-mashina-clean-test
	python3 tests/test_plan_mashina.py ./build/plan-mashina-clean-test --clean-pool
	./build/install-mashina-clean-test

test-legacy-sum1: build/plan-sum1-test build/install-sum1-test build/release-hash-test
	python3 tests/test_plan_sum1.py ./build/plan-sum1-test
	./build/install-sum1-test
	./build/release-hash-test

test-standard: build/standard-test
	python3 tests/test_standard.py ./build/standard-test

test-browser: build/browser-test
	./build/browser-test

test-chain: build/app-chain-test
	./build/app-chain-test
	python3 tests/test_app_wrap.py

test-backup: build/raw-backup-test
	./build/raw-backup-test

build/test_reader: tests/test_reader.c src/usb/reader.h vendor/usb_storage_fat.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O1 -g -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer -Ivendor -Isrc/usb -Isrc/ui $< -o $@

build/fwsc-info: tools/fwsc_info.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/firmware -Isrc/flash tools/fwsc_info.c src/firmware/fwsc.c -o $@

build/device-test: tests/test_device.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/firmware -Isrc/flash tests/test_device.c src/firmware/fwsc.c -o $@

build/plan-test: tests/test_plan.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/firmware -Isrc/flash tests/test_plan.c src/firmware/fwsc.c -o $@

build/install-test: tests/test_install.c src/flash/install.c src/flash/install.h src/flash/sha256.c src/flash/sha256.h src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/firmware -Isrc/flash tests/test_install.c src/flash/install.c src/flash/sha256.c -o $@

build/plan-mashina-test: tests/test_plan.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -Isrc/firmware -Isrc/flash tests/test_plan.c src/firmware/fwsc.c -o $@

build/install-mashina-test: tests/test_install.c src/flash/install.c src/flash/install.h src/flash/sha256.c src/flash/sha256.h src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -Isrc/firmware -Isrc/flash tests/test_install.c src/flash/install.c src/flash/sha256.c -o $@

build/plan-mashina-clean-test: tests/test_plan.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -Isrc/firmware -Isrc/flash tests/test_plan.c src/firmware/fwsc.c -o $@

build/install-mashina-clean-test: tests/test_install.c src/flash/install.c src/flash/install.h src/flash/sha256.c src/flash/sha256.h src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_MASHINA_TRANSITION=1 -DML_MASHINA_CLEAN_POOL=1 -Isrc/firmware -Isrc/flash tests/test_install.c src/flash/install.c src/flash/sha256.c -o $@

build/plan-sum1-test: tests/test_plan.c src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_SUM1_TRANSITION=1 -Isrc/firmware -Isrc/flash tests/test_plan.c src/firmware/fwsc.c -o $@

build/install-sum1-test: tests/test_install.c src/flash/install.c src/flash/install.h src/flash/sha256.c src/flash/sha256.h src/firmware/fwsc.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_SUM1_TRANSITION=1 -Isrc/firmware -Isrc/flash tests/test_install.c src/flash/install.c src/flash/sha256.c -o $@

build/release-hash-test: tests/test_release_hash.c archive/sum1/sum1_release.c archive/sum1/sum1_release.h src/flash/sha256.c src/flash/sha256.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/flash -Iarchive/sum1 tests/test_release_hash.c archive/sum1/sum1_release.c src/flash/sha256.c -o $@

build/standard-test: tests/test_standard.c src/firmware/standard.c src/firmware/standard.h src/firmware/fwsc.c src/firmware/fwsc.h src/flash/install.c src/flash/install.h src/flash/sha256.c src/flash/sha256.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DML_STANDARD_INSTALL=1 -Isrc/firmware -Isrc/flash tests/test_standard.c src/firmware/standard.c src/firmware/fwsc.c src/flash/install.c src/flash/sha256.c -o $@

build/browser-test: tests/test_browser.c src/ui/browser.h src/usb/reader.h vendor/usb_storage_fat.h src/flash/device_read.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined -fno-sanitize-recover=all -Ivendor -Isrc/usb -Isrc/ui tests/test_browser.c -o $@

build/app-chain-test: tests/test_app_chain.c src/bootloader/app_chain.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/bootloader tests/test_app_chain.c -o $@

build/raw-backup-test: tests/test_raw_backup.c src/backup/backup.h src/backup/session.h src/usb/reader.h vendor/usb_storage_fat.h vendor/usb_storage_write.h
	mkdir -p build
	$(HOSTCC) -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined -fno-sanitize-recover=all -Ivendor -Isrc/usb -Isrc/ui -Isrc/backup $< -o $@

# Current USB loader and diagnostic RAM bootstrap. The build is identical to v0.1.0 in compile options and object ordering.
build/start.o: src/runtime/start.S
	mkdir -p build
	$(CC_FM1) -target pi32v2 -mcpu=r3 -c $< -o $@

build/libc.o: src/runtime/mini_libc.c
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -c $< -o $@

build/sha256.o: src/flash/sha256.c src/flash/sha256.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Isrc/flash -c $< -o $@

build/fwsc.o: src/firmware/fwsc.c src/firmware/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@

build/device.o: src/flash/device_read.c src/flash/device_read.h src/firmware/fwsc.h src/flash/install.h src/firmware/standard.h vendor/fm1_time.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -DML_DEVICE_WRITE=1 -c $< -o $@

build/install.o: src/flash/install.c src/flash/install.h src/flash/sha256.h src/firmware/fwsc.h src/firmware/standard.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@

build/standard.o: src/firmware/standard.c src/firmware/standard.h src/firmware/fwsc.h
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -c $< -o $@

build/usb-bootstrap.o: src/usb/usb_bootstrap.c src/bootloader/app_chain.h src/usb/reader.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Oz -flto=full -DML_USB_INSTALLER_BOOT=1 -c $< -o $@

loader: build/loader/mashina-loader-usb-bootstrap-ram.bin build/loader/LOADER/LOADER.BIN
	python3 tools/check_elf.py build/loader-chain.elf build/loader/mashina-loader-usb-bootstrap-ram.bin 0x01c48000 0x01c58000
	python3 tools/check_elf.py build/loader-app.elf build/loader-app.raw 0x01c30000 0x01c48000
	cp docs/BUILDING.md build/loader/READ-ME-FIRST.md
	(cd build/loader && sha256sum mashina-loader-usb-bootstrap-ram.bin LOADER/LOADER.BIN > SHA256SUMS)

build/loader-app.o: src/ui/main.c src/usb/reader.h src/ui/browser.h src/backup/backup.h src/backup/session.h src/firmware/fwsc.h src/flash/device_read.h src/flash/install.h src/firmware/standard.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) $(STD_FLAGS) -Isrc/backup -DML_USB_AUTO_BACKUP=1 -DML_FWSC_BROWSER=1 -DML_USB_APP_START=1 -DPHASE3_RAM=1 -DPHASE3_DEEP=1 -DPHASE3_DEVICE=1 -DPHASE4_PLAN=1 -DPHASE4_INSTALL=1 -DPHASE4_FULL_TEST=1 -DML_DEVICE_WRITE=1 -c $< -o $@

build/loader-app.elf: build/start.o build/loader-app.o build/fwsc.o build/device.o build/install.o build/standard.o build/sha256.o build/libc.o src/runtime/loader.ld
	$(LD_FM1) --gc-sections -T src/runtime/loader.ld -Map build/loader-app.map -o $@ $(filter %.o,$^)

build/loader-app.raw: build/loader-app.elf
	$(OBJCOPY) -O binary -j .text $< $@

build/loader-app.stamp: build/loader-app.raw tools/make_loader_app.py tools/check_elf.py
	python3 tools/check_elf.py build/loader-app.elf build/loader-app.raw 0x01c30000 0x01c48000
	python3 tools/make_loader_app.py build/loader-app.raw build/loader/LOADER/LOADER.BIN build/p9b_app_expected.h
	touch $@

build/loader/LOADER/LOADER.BIN build/p9b_app_expected.h: build/loader-app.stamp
	@test -s $@

build/loader-chain.o: src/ui/main.c src/bootloader/app_chain.h src/flash/sha256.h build/p9b_app_expected.h $(wildcard vendor/*)
	mkdir -p build
	$(CC_FM1) $(CFLAGS_FM1) -Isrc/bootloader -Isrc/flash -DPHASE2_RAM=1 -DML_USB_APP_CHAIN=1 -DML_USB_AUTO_CHAIN=1 -c $< -o $@

build/loader-chain.elf: build/start.o build/loader-chain.o build/usb-bootstrap.o build/sha256.o build/libc.o src/runtime/chain.ld
	$(LD_FM1) --gc-sections -T src/runtime/chain.ld -Map build/loader-chain.map -o $@ $(filter %.o,$^)

build/loader/mashina-loader-usb-bootstrap-ram.bin: build/loader-chain.elf
	mkdir -p build/loader
	$(OBJCOPY) -O binary -j .text $< $@

clean:
	rm -rf build
