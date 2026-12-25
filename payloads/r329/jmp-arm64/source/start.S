/* SPDX-License-Identifier: MIT */

/* Request an AArch64 warm reset of CPU0 from the AArch32 FEL scratchpad. */
	.syntax unified
	.arm
	.section .text.start, "ax"
	.global _start
_start:
	/* RVBARADDR0 has already been set and checked by the host. */
	mrc	p15, 0, r0, c12, c0, 2
	orr	r0, r0, #3		/* RMR.RR | RMR.AA64 */
	dsb	sy
	mcr	p15, 0, r0, c12, c0, 2
	isb
1:	wfi
	b	1b
