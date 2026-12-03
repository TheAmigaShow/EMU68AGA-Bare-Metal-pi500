// SPDX-License-Identifier: GPL-2.0-only
.section .text.entry,"ax"
.global _start
_start:
    msr daifset, #0xf
    mrs x1, mpidr_el1
    // BCM2712 encodes core number in Aff1. Accept only the primary PE.
    tst x1, #0xffff
    b.ne park
    ldr x1, =__stack_top
    mov sp, x1
    adr x1, __bss_start
    ldr x2, =__bss_end
zero_bss:
    cmp x1, x2
    b.hs run
    str xzr, [x1], #8
    b zero_bss
run:
    mrs x1, CurrentEL
    cmp x1, #8
    b.ne enable_fp
    msr cptr_el2, xzr
enable_fp:
    mrs x1, cpacr_el1
    orr x1, x1, #(3 << 20)
    msr cpacr_el1, x1
    isb
    bl boot
park:
    wfe
    b park
