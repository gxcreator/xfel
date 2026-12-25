/* SPDX-License-Identifier: MIT */

OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

SECTIONS
{
	.text :
	{
		*(.text.start)
		*(.text*)
		*(.rodata*)
	} > ram

	.data : { *(.data*) } > ram
	.bss (NOLOAD) : { *(.bss*) *(COMMON) } > ram
	/DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) }

	ASSERT(SIZEOF(.bss) == 0, "payload needs BSS initialization")
}
