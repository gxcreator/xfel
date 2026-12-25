# R329 FEL payloads

The normal XFEL build uses the byte arrays in `chips/r329.c` and needs no
ARM toolchain. Each operation has its own `Makefile`, `link.ld` and
`source/start.S`. For example, `make -C payloads/r329/spi` builds
`payloads/r329/spi/output/spi.bin`. The operations share the build rules,
linker sections and headers in `common.mk`, `common.ld` and `include/`.

## Build and test

To verify the checked-in arrays from the XFEL source directory:

```sh
make -C payloads/r329 clean
make -C payloads/r329 check     # Build all six binaries and compare with chips/r329.c
make -C payloads/r329 test      # Run the embedded code offline
```

After changing the payload sources, run `make -C payloads/r329 update` to
replace the arrays in `chips/r329.c`, then run `make` to rebuild XFEL.

The payload builds use Clang, LLD and `llvm-objcopy` by default. Clang
23.1.7 reproduces the embedded instructions. To use a GNU ARM toolchain,
set `CROSS` (for example, `CROSS=arm-none-eabi-`) after cleaning. Other
compilers and versions can produce different bytes.

`check` and `update` require Python 3. `test` also needs Unicorn 2 and runs
directly against the arrays in `chips/r329.c`, with simulated memory and
registers. It does not access USB.

## Memory map

The Cortex-A53 executes FEL calls in AArch32. `read32`, `write32` and
`jmp-arm64` run at the scratchpad address reported by the ROM. The other
payloads use SRAM A2:

| Address | Use |
| --- | --- |
| `0x118000` | Code and constants (4 KiB) |
| `0x119000` | Private stack, grows down from `0x11a000` |
| `0x11a000` | Little-endian argument/result word, then up to 4 KiB of commands |
| `0x120000` | 64 KiB SPI data buffer, ending before the ROM table at `0x130000` |

Run DDR, SPI and eFuse commands before loading any image that uses this
workspace. SPI0 uses PC0 (CS0), PC1 (MISO), PC3 (MOSI) and PC4 (CLK) in
mode 0 at 24 MHz. SPI operations do not need DDR.

## Hardware references

- Allwinner R329 Datasheet v1.0, sections 2.4 and 4; User Manual v1.0,
  sections 3.1–3.3, 3.6, 3.14, 4.1, 7.3, 7.7 and 8.2.
- [linux-sunxi FEL SRAM layout and RVBAR](https://github.com/linux-sunxi/sunxi-tools/blob/master/soc_info.c).
- Sipeed's [R329 controller and PHY settings](https://github.com/sipeed/u-boot/blob/r329-wip/arch/arm/mach-sunxi/dram_sun50i_r329.c)
  and [DDR3 timings](https://github.com/sipeed/u-boot/blob/r329-wip/arch/arm/mach-sunxi/dram_timings/ddr3_r329.c).
- Linux [R329 SPI controller](https://github.com/torvalds/linux/blob/master/drivers/spi/spi-sun6i.c)
  and [SPI NAND plane selection](https://github.com/torvalds/linux/blob/master/drivers/mtd/nand/spi/core.c).
