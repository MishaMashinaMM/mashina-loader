/* SPDX-License-Identifier: GPL-3.0-only */
/* Non-returning ROM run-ram entry. Leave the original flash entirely alone. */
.section .text.entry,"ax",@progbits
.globl _start
_start:
    cli
    sp = _stack_top
    ssp = _sstack_top
    call probe_main
1:
    goto 1b
