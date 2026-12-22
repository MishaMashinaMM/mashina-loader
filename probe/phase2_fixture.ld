/* SPDX-License-Identifier: GPL-3.0-only */
ENTRY(fixture_entry)
MEMORY { PAYLOAD (rwx) : ORIGIN = 0x01C28000, LENGTH = 0x8000 }
SECTIONS {
    .text : { KEEP(*(.text.entry)) *(.text*) *(.rodata*) . = ALIGN(4); } > PAYLOAD
    .unexpected (NOLOAD) : { *(.data*) *(.sdata*) *(.bss*) *(.sbss*) *(COMMON) } > PAYLOAD
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
ASSERT(fixture_entry == 0x01C28000, "fixture entry not at first byte")
ASSERT(SIZEOF(.unexpected)==0, "fixture must be pure code")
