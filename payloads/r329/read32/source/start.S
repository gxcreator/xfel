/* SPDX-License-Identifier: MIT */

	.syntax unified
	.arm
	.section .text.start, "ax"
	.global _start
_start:
	adr	r0, params
	ldr	r1, [r0]
	ldr	r2, [r1]
	str	r2, [r0, #4]
	dsb	sy
	bx	lr
params:
