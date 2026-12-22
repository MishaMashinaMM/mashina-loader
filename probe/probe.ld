/* SPDX-License-Identifier: GPL-3.0-only */
ENTRY(_start)
MEMORY { PROBE (rwx) : ORIGIN = 0x01C30000, LENGTH = 0x18000 }
SECTIONS {
    .text : { KEEP(*(.text.entry)) *(.text*) *(.rodata*) *(.data*) *(.sdata*) . = ALIGN(4); _image_end = .; } > PROBE
    .bss (NOLOAD) : { . = ALIGN(4); _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > PROBE
    _stack_top = 0x01C7A000;
    _sstack_top = 0x01C7C000;
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
ASSERT(_start == 0x01C30000, "RAM entry not at first byte")
ASSERT(_bss_end <= 0x01C48000, "probe overlaps fixture or stack")
