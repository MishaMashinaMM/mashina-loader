/* SPDX-License-Identifier: GPL-3.0-only */
/* The only program the probe may execute. No I/O, data references or writes. */
#include <stdint.h>
__attribute__((section(".text.entry"),used)) uint32_t fixture_entry(void) { return 0x4d4c4f4bu; }
