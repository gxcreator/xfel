/* SPDX-License-Identifier: MIT */
/*
 * SID programming interface shared with R528. Keep the high voltage switch
 * (R329 User Manual 3.14.6.20) under local control, independent of USB.
 */
#include <io.h>

enum {
	SID_PRCTL	= 0x03006000 + 0x040,
	SID_PRKEY	= 0x03006000 + 0x050,
	SID_RDKEY	= 0x03006000 + 0x060,
	EFUSE_HV_SWITCH	= 0x07090000 + 0x204,
	SID_READ	= BIT(1),
	SID_PROGRAM	= BIT(0),
	EFUSE_SIZE	= 128,
	EFUSE_PROGRAM	= 0x50524f47,
};

static int sid_command(uint32_t offset, uint32_t op)
{
	int ok;

	write32(SID_PRCTL, offset << 16);
	write32(SID_PRCTL, (offset << 16) | (0xac << 8) | op);
	ok = wait_bits(SID_PRCTL, op, 0, 250000);
	write32(SID_PRCTL, 0);
	return ok;
}

/* A read returns a word in args[1]. Programming takes a mask of bits to set. */
uint32_t sys_efuse_run(uint32_t * args, uint32_t write)
{
	uint32_t offset = args[0];
	uint32_t old, bits;
	int ok;

	if(offset >= EFUSE_SIZE || (offset & 3) || (read32(SID_PRCTL) & 3))
		return 0;
	if(!sid_command(offset, SID_READ))
		return 0;
	old = read32(SID_RDKEY);
	if(!write)
	{
		args[1] = old;
		return 1;
	}
	if(write != EFUSE_PROGRAM || (read32(EFUSE_HV_SWITCH) & 1))
		return 0;
	bits = args[1] & ~old;
	if(!bits)
		return 1;
	write32(EFUSE_HV_SWITCH, 1);
	udelay(1000);
	ok = read32(EFUSE_HV_SWITCH) & 1;
	if(ok)
	{
		write32(SID_PRKEY, bits);
		ok = sid_command(offset, SID_PROGRAM);
		write32(SID_PRKEY, 0);
	}
	write32(EFUSE_HV_SWITCH, 0);
	udelay(1000);
	return ok && !(read32(EFUSE_HV_SWITCH) & 1) && sid_command(offset, SID_READ) && read32(SID_RDKEY) == (old | bits);
}
