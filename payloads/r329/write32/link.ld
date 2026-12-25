/* Position-independent code followed by address and value in FEL scratchpad. */
MEMORY
{
	ram : ORIGIN = 0, LENGTH = 0x100 - 8
}
INCLUDE ../common.ld
