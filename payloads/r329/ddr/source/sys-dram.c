/* SPDX-License-Identifier: MIT */
/*
 * R329 in-package x16 DDR3. Clock tree: R329 User Manual v1.0, ch. 3.3.
 * The controller registers are omitted from ch. 4.1. Register offsets,
 * package wiring and timing data: Icenowy Zheng's R329 bring-up, see
 * https://github.com/sipeed/u-boot/tree/r329-wip/arch/arm/mach-sunxi
 * (dram_sun50i_r329.c and dram_timings/ddr3_r329.c).
 */
#include <io.h>
#include <r329/reg-dram.h>

#define PLL_AUDIO0	0x07011020
#define PLL_PAT0	0x07011120
#define PLL_PAT1	0x07011124
#define MBUS_CFG	0x02001540
#define DRAM_CLK	0x02001800
#define DRAM_BGR	0x0200180c
#define DRAM		0x40000000

static int mctl_sys_init(void)
{
	/* R329 PRCM analog setup, then PLL_AUDIO0 P1 = 1548.288 MHz. */
	write32(0x07010250, 0x10);
	write32(0x07010310, 0x330000);
	write32(0x07010310, 0x330003);
	write32(PLL_AUDIO0, 0x09023f00);
	write32(PLL_PAT0, 0xc0070624);
	write32(PLL_PAT1, 0);
	udelay(5);
	setbits_le32(PLL_AUDIO0, BIT(31) | BIT(29));
	if(!wait_bits(PLL_AUDIO0, BIT(28), BIT(28), 10000))
		return 0;

	clrbits_le32(MBUS_CFG, BIT(31) | BIT(30));
	clrbits_le32(DRAM_BGR, BIT(0));
	udelay(5);
	write32(DRAM_BGR, 0);
	clrbits_le32(DRAM_CLK, BIT(30));
	udelay(5);
	clrbits_le32(DRAM_CLK, BIT(31));
	udelay(5);
	setbits_le32(DRAM_CLK, BIT(27));
	write32(DRAM_CLK, 3 << 24);	/* AUDIO0 P1, N = M = 1 */
	write32(DRAM_BGR, BIT(16));
	setbits_le32(MBUS_CFG, BIT(30));
	setbits_le32(DRAM_CLK, BIT(30));
	setbits_le32(DRAM_BGR, BIT(0));
	setbits_le32(DRAM_CLK, BIT(31));
	setbits_le32(DRAM_CLK, BIT(27));
	if(!wait_bits(DRAM_CLK, BIT(27), 0, 10000))
		return 0;
	write32(PHY(0x0c), 0x8000);

	/* Keep only the CPU master active during training and sizing. */
	write32(COM(0x20), 1);
	write32(COM(0x24), 0);
	write32(COM(0x28), 0);
	return 1;
}

static void mctl_set_remap(void)
{
	/* Packed AC pin maps, selected by SID[0x20]. Bits 27:24 > 12
	 * denote a package with straight-through routing. */
	static const uint32_t maps[][4] = {
		{ 0x08d08c40, 0x240030c5, 0x00000107, 0x2b4b4d60 },
		{ 0x02d20ca0, 0x24851cc2, 0x000031c9, 0x2b4b4573 },
	};
	uint32_t wiring = (read32(0x03006220) >> 24) & 15;

	if(wiring <= 12)
	{
		for(int i = 0; i < 4; i++)
			write32(COM(0x500 + 4 * i), maps[wiring == 12][i]);
		setbits_le32(COM(0x500), BIT(0));
	}
}

static void mctl_set_timing_params(void)
{
	/* MR0..3: BL8, CL11, WR12, CWL8, DRAM ODT off. */
	write32(PHY(0x30), 0x1c70);
	write32(PHY(0x34), 2);
	write32(PHY(0x38), 0x18);
	write32(PHY(0x3c), 0);

	/* Controller timings in half-rate (387 MHz) cycles. */
	write32(PHY(0x58), 0x0c14190f);	/* WTP, FAW, RASmax, RAS */
	write32(PHY(0x5c), 0x00040415);	/* XP, RTP, RC */
	write32(PHY(0x60), 0x0406050a);	/* CWL, CL, RD2WR, WR2RD */
	write32(PHY(0x64), 0x0000400c);	/* MRD, MOD */
	write32(PHY(0x68), 0x06020406);	/* RCD, CCD, RRD, RP */
	write32(PHY(0x6c), 0x05050403);	/* CKSRX, CKSRE, CKESR, CKE */
	clrsetbits_le32(PHY(0x78), 0xf000ffff, 0xf0006610);
	write32(PHY(0x80), 0x02040102);	/* PHY read/write latency */

	/* 500 us, 360 ns, 200 us, 1 us, rounded up at the DDR clock. */
	write32(PHY(0x50), (280 << 20) | 387501);
	write32(PHY(0x54), (776 << 20) | 155001);
	write32(PHY(0x90), (95 << 16) | 136);	/* tREFI / 32, tRFC */
	write32(PHY(0x94), 47 << 16);
	clrsetbits_le32(COM(0x0c), 0xfff, 387);
}

static void mctl_configure_phy(void)
{
	clrsetbits_le32(PHY(0x110), 0x7f7f7f7f, 0x48484848);
	clrsetbits_le32(PHY(0x114), 0x7f, 0x48);
	clrsetbits_le32(COM(0x08), 0x3f00, 0x2000);

	/* BL8, DDR3, 2T, 16 bits, 2 KiB page, 14 rows, 8 banks, one rank. */
	write32(COM(0), 0x004318d4);
	write32(PHY(0x120), 0x201);
	mctl_set_remap();
	mctl_set_timing_params();

	clrsetbits_le32(PGCR(2), 0xf00, 0x300);
	setbits_le32(PHY(0x208), BIT(1));	/* keep AC receiver on */
	clrbits_le32(PGCR(0), BIT(26));
	for(int lane = 0; lane < 2; lane++)
	{
		clrsetbits_le32(DX(lane, 0x44), 0xf63e, 0x420);
		/* Read delay for DQ0..7 and DM; write delay for DQS. */
		for(int i = 0; i < 9; i++)
			write32(DX(lane, 0x10 + i * 4), 10);
		write32(DX(lane, 0x34), 4 << 8);
		write32(DX(lane, 0x38), 0);
		write32(DX(lane, 0x3c), (lane ? 2 : 4) << 24);
	}
	for(int i = 0; i < 31; i++)
		write32(PHY(0x210 + i * 4), 0);
	setbits_le32(PGCR(0), BIT(26));
	setbits_le32(PGCR(2), 3 << 6);	/* automatic DQS gating */
	clrsetbits_le32(PHY(0xc0), 0x0fffffff, 0x01000001);
	udelay(50);
	clrsetbits_le32(ZQCR, 0x03ffffff, 0x02000bfb);
}

static int mctl_phy_init(void)
{
	/* ZQ, PLL, delay calibration, PHY and DRAM reset/init, DQS gate. */
	write32(PIR, 0x5f3);
	if(!wait_bits(PGSR, BIT(0), BIT(0), 100000) || (read32(PGSR) & 0x0fe00000))
		return 0;
	if(!wait_bits(STATR, BIT(0), BIT(0), 10000))
		return 0;
	setbits_le32(PHY(0x8c), BIT(31));
	udelay(10);
	clrbits_le32(PHY(0x8c), BIT(31));
	udelay(10);
	setbits_le32(COM(0x14), BIT(31));
	clrbits_le32(PGCR(3), 0x06000000);
	udelay(1);
	clrbits_le32(PHY(0xa0), 0xffff);
	clrbits_le32(PHY(0x04), BIT(0));
	clrbits_le32(PGCR(0), 0xf000);
	setbits_le32(ZQCR, BIT(31));
	clrbits_le32(PGCR(2), BIT(13));
	return 1;
}

static uint32_t mctl_auto_detect_dram_size(void)
{
	uint32_t a, b, first, second, size, end;
	int ok;

	/* Only row A13 differs: 128 MiB (N3/S3) aliases on a 256 MiB map. */
	a = read32(DRAM);
	b = read32(DRAM + BIT(27));
	write32(DRAM, 0x55aa33cc);
	write32(DRAM + BIT(27), 0xaa55cc33);
	__asm__ volatile("dsb sy" ::: "memory");
	first = read32(DRAM);
	second = read32(DRAM + BIT(27));
	write32(DRAM + BIT(27), b);
	write32(DRAM, a);
	__asm__ volatile("dsb sy" ::: "memory");
	if(second != 0xaa55cc33 || (first != 0x55aa33cc && first != second))
		return 0;
	if(first == second)
		clrsetbits_le32(COM(0), 0xf0, 12 << 4);

	/* Verify both ends of the final mapping, including both byte lanes. */
	size = first == second ? 128 : 256;
	end = DRAM + (size << 20) - 4;
	a = read32(DRAM);
	b = read32(end);
	write32(DRAM, 0x12345678);
	write32(end, 0xedcba987);
	__asm__ volatile("dsb sy" ::: "memory");
	ok = read32(DRAM) == 0x12345678 && read32(end) == 0xedcba987;
	write32(end, b);
	write32(DRAM, a);
	return ok ? size : 0;
}

uint32_t sys_dram_init(void)
{
	uint32_t size;

	if(!mctl_sys_init())
		return 1;
	mctl_configure_phy();
	if(!mctl_phy_init())
		return 2;
	size = mctl_auto_detect_dram_size();
	if(!size)
		return 3;
	write32(COM(0x20), 0xffffffff);
	write32(COM(0x24), 0x7f);
	write32(COM(0x28), 0xffff);
	return size;
}
