/* SPDX-License-Identifier: MIT */
/* R329 User Manual v1.0 sections 3.3.6, 7.3 and 7.7. */
#include <io.h>

#define PC_CFG0		0x02000448
#define SPI0_CLK	0x02001940
#define SPI_BGR		0x0200196c
#define SPI0_BASE	0x04025000
#define SPI_CMDLEN	4096
#define SPI_SWAPBUF	0x00120000
#define SPI_SWAPLEN	65536

enum {
	SPI_GCR	= 0x04,
	SPI_TCR	= 0x08,
	SPI_ISR	= 0x14,
	SPI_FCR	= 0x18,
	SPI_FSR	= 0x1c,
	SPI_MBC	= 0x30,
	SPI_MTC	= 0x34,
	SPI_BCC	= 0x38,
	SPI_TXD	= 0x200,
	SPI_RXD	= 0x300,
};

/* Mode 0, normal sampling at 24 MHz, manual active-low CS0. */
#define CS_LOW		(BIT(13) | BIT(6) | BIT(2))
#define CS_HIGH		(CS_LOW | BIT(7))
#define FIFO_RESET	(BIT(31) | BIT(15))
#define FIFO_ERRORS	(0xf << 8)

static int sys_spi_init(void)
{
	/* DCXO24M, M=N=1. This controller has no SPI_CCR. */
	write32(SPI0_CLK, BIT(31));
	setbits_le32(SPI_BGR, BIT(16) | BIT(0));
	write32(SPI0_BASE + SPI_GCR, BIT(31) | BIT(7) | BIT(1) | BIT(0));
	if(!wait_bits(SPI0_BASE + SPI_GCR, BIT(31), 0, 1000))
		return 0;
	write32(SPI0_BASE + SPI_TCR, CS_HIGH);
	write32(SPI0_BASE + SPI_FCR, FIFO_RESET);
	if(!wait_bits(SPI0_BASE + SPI_FCR, FIFO_RESET, 0, 1000))
		return 0;
	write32(SPI0_BASE + SPI_ISR, FIFO_ERRORS);

	/* PC0 CS0, PC1 MISO, PC3 MOSI, PC4 CLK. Leave WP/HOLD alone. */
	clrsetbits_le32(PC_CFG0, 0x77077, 0x44044);
	return 1;
}

static inline void sys_spi_select(void)
{
	write32(SPI0_BASE + SPI_TCR, CS_LOW);
}

static inline void sys_spi_deselect(void)
{
	write32(SPI0_BASE + SPI_TCR, CS_HIGH);
}

static int sys_spi_transfer(const uint8_t * tx, uint8_t * rx, uint32_t count)
{
	uint32_t n, i;
	uint8_t val;

	while(count)
	{
		/* Drain the RX FIFO even on transmit-only bursts. */
		n = count < 64 ? count : 64;
		write32(SPI0_BASE + SPI_MBC, n);
		write32(SPI0_BASE + SPI_MTC, n);
		write32(SPI0_BASE + SPI_BCC, n);
		for(i = 0; i < n; i++)
			write8(SPI0_BASE + SPI_TXD, tx ? *tx++ : 0xff);
		setbits_le32(SPI0_BASE + SPI_TCR, BIT(31));
		if(!wait_bits(SPI0_BASE + SPI_TCR, BIT(31), 0, 1000) ||
		   !wait_bits(SPI0_BASE + SPI_FSR, 0xff, n, 1000) || (read32(SPI0_BASE + SPI_ISR) & FIFO_ERRORS))
			return 0;
		for(i = 0; i < n; i++)
		{
			val = read8(SPI0_BASE + SPI_RXD);
			if(rx)
				*rx++ = val;
		}
		count -= n;
	}
	return 1;
}

static int sys_spi_wait_ready(int nand, uint32_t start)
{
	/* NOR RDSR or NAND GET_FEATURE(status). Each retry is a new command. */
	uint8_t tx[] = { nand ? 0x0f : 0x05, nand ? 0xc0 : 0xff, 0xff };
	uint8_t rx[3];
	int n = nand ? 3 : 2;

	do {
		if(!sys_spi_transfer(tx, rx, n))
			return 0;
		if(!(rx[n - 1] & 1))
			return !nand || !(rx[n - 1] & 0x0c); /* P_FAIL, E_FAIL */
		sys_spi_deselect();
		udelay(1);
		sys_spi_select();
	} while(ticks() - start < 5 * 24000000);
	return 0;
}

/* The FEL SPI bytecode in fel.h uses unaligned little-endian operands. */
static uint32_t get_unaligned_le32(const uint8_t * p)
{
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

enum {
	SPI_CMD_END		= 0x00,
	SPI_CMD_INIT		= 0x01,
	SPI_CMD_SELECT		= 0x02,
	SPI_CMD_DESELECT	= 0x03,
	SPI_CMD_FAST		= 0x04,
	SPI_CMD_TXBUF		= 0x05,
	SPI_CMD_RXBUF		= 0x06,
	SPI_CMD_SPINOR_WAIT	= 0x07,
	SPI_CMD_SPINAND_WAIT	= 0x08,
};

uint32_t sys_spi_run(const uint8_t * p, uint32_t size)
{
	const uint8_t * end;
	uint32_t addr, len, start;
	uint8_t cmd;

	if(!size || size > SPI_CMDLEN)
		return 2;
	start = ticks();
	end = p + size;
	while(p < end)
	{
		cmd = *p++;
		switch(cmd)
		{
		case SPI_CMD_END:
			/* Selection may intentionally span multiple FEL calls. */
			if(p == end)
				return 0;
			goto error;
		case SPI_CMD_INIT:
			if(!sys_spi_init())
				return 1;
			break;
		case SPI_CMD_SELECT:
			sys_spi_select();
			break;
		case SPI_CMD_DESELECT:
			sys_spi_deselect();
			break;
		case SPI_CMD_FAST:
			if(p == end)
				goto error;
			len = *p++;
			if(len > (uint32_t)(end - p) || !sys_spi_transfer(p, 0, len))
				goto error;
			p += len;
			break;
		case SPI_CMD_TXBUF:
		case SPI_CMD_RXBUF:
			if(end - p < 8)
				goto error;
			addr = get_unaligned_le32(p);
			len = get_unaligned_le32(p + 4);
			p += 8;
			if(len > SPI_SWAPLEN || addr - SPI_SWAPBUF > SPI_SWAPLEN - len)
				goto error;
			if(!sys_spi_transfer(cmd == SPI_CMD_TXBUF ? (uint8_t *)addr : 0,
			                     cmd == SPI_CMD_RXBUF ? (uint8_t *)addr : 0, len))
				goto error;
			break;
		case SPI_CMD_SPINOR_WAIT:
		case SPI_CMD_SPINAND_WAIT:
			if(!sys_spi_wait_ready(cmd == SPI_CMD_SPINAND_WAIT, start))
				goto error;
			break;
		default:
			goto error;
		}
	}
error:
	sys_spi_deselect();
	return 2;
}
