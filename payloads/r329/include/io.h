/* SPDX-License-Identifier: MIT */

#ifndef R329_IO_H
#define R329_IO_H

#include <stdint.h>

#define BIT(n)		(1U << (n))

static inline uint8_t read8(uintptr_t addr)
{
	return *(volatile uint8_t *)addr;
}

static inline void write8(uintptr_t addr, uint8_t val)
{
	*(volatile uint8_t *)addr = val;
}

static inline uint32_t read32(uintptr_t addr)
{
	return *(volatile uint32_t *)addr;
}

static inline void write32(uintptr_t addr, uint32_t val)
{
	*(volatile uint32_t *)addr = val;
}

static inline void clrsetbits_le32(uintptr_t addr, uint32_t clear, uint32_t set)
{
	write32(addr, (read32(addr) & ~clear) | set);
}

static inline void clrbits_le32(uintptr_t addr, uint32_t mask)
{
	write32(addr, read32(addr) & ~mask);
}

static inline void setbits_le32(uintptr_t addr, uint32_t mask)
{
	write32(addr, read32(addr) | mask);
}

/* The A53 physical counter is clocked by the 24 MHz oscillator. */
static inline uint32_t ticks(void)
{
	uint32_t lo, hi;

	__asm__ volatile("isb; mrrc p15, 0, %0, %1, c14" : "=r"(lo), "=r"(hi) :: "memory");
	return lo;
}

static inline void udelay(uint32_t us)
{
	uint32_t start = ticks();

	while(ticks() - start < us * 24)
		;
}

static inline int wait_bits(uintptr_t addr, uint32_t mask, uint32_t value, uint32_t us)
{
	uint32_t start = ticks();

	do {
		if((read32(addr) & mask) == value)
			return 1;
	} while(ticks() - start < us * 24);
	return 0;
}

#endif /* R329_IO_H */
