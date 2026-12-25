/* SPDX-License-Identifier: MIT */

/* Code occupies 0x118000..0x118fff, followed by a 4 KiB descending stack.
 * The mailbox starts with an argument/result word, then the command data. */
#define R329_MAILBOX	0x0011a000

	.macro fel_entry function
	.syntax unified
	.arm
	.section .text.start, "ax"
	.global _start
_start:
	/* DDR, SPI and SID share the same load address. */
	mov	r0, #0
	dsb	sy
	mcr	p15, 0, r0, c7, c5, 0
	dsb	sy
	isb
	mov	r2, sp
	ldr	sp, =R329_MAILBOX
	push	{r2, lr}
	ldr	r0, =R329_MAILBOX
	ldr	r1, [r0], #4
	bl	\function
	ldr	r1, =R329_MAILBOX
	str	r0, [r1]
	dsb	sy
	pop	{r2, lr}
	mov	sp, r2
	bx	lr
	.endm
