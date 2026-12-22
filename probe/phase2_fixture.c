/* SPDX-License-Identifier: GPL-3.0-only */
/* Harmless stage-2 ABI fixture: no I/O, data references, or writes. */
#include <stdint.h>
__attribute__((section(".text.entry"),used))
uint32_t fixture_entry(uint32_t lsb_mhz) {
    return lsb_mhz==60u ? 0x4d4c4f4bu : 0u;
}
