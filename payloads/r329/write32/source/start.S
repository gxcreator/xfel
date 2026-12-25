/* SPDX-License-Identifier: MIT */

	.syntax unified
	.arm
	.section .text.start, "ax"
	.global _start
_start:
	adr	r0, params
	ldm	r0, {r1, r2}
	str	r2, [r1]
	dsb	sy
	bx	lr
params:
