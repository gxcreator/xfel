/* SPDX-License-Identifier: MIT */

#ifndef R329_REG_DRAM_H
#define R329_REG_DRAM_H

#define COM(off)	(0x03102000 + (off))
#define PHY(off)	(0x03103000 + (off))
#define DX(lane, off)	PHY(0x300 + (lane) * 0x80 + (off))
#define PIR		PHY(0x000)
#define PGSR		PHY(0x010)
#define STATR		PHY(0x018)
#define PGCR(n)		PHY(0x100 + (n) * 4)
#define ZQCR		PHY(0x140)

#endif /* R329_REG_DRAM_H */
