# extra

Run chip-specific extra commands. The available commands differ per chip.

## Usage

```shell
xfel extra [...]
```

## Description

The `extra` command invokes chip-specific functionality such as efuse access, multi-core boot, and secure boot checks. The exact subcommands depend on the connected chip. Running `xfel extra` without arguments prints the usage of the supported extra commands for the current chip.

### Common extra commands

| Subcommand | Description | Supported chips (partial) |
|------------|-------------|---------------------------|
| `efuse dump` | Dump all efuse information | D1/F133, R329, R528/T113, V821, V851/V853, A523/A527/T527, T153, R128, V3s/S3, A40i/R40, F101 |
| `efuse read32 <offset>` | Read a 32-bit value from efuse | same as above |
| `efuse write32 <offset> <value>` | Write a 32-bit value to efuse | same as above |
| `efuse write <offset> <file>` | Write a file to efuse | same as above |
| `exec arm64 <address>` | Boot the ARM64 core and jump to address | A523/A527/T527, R329 |
| `exec riscv <address>` | Boot the RISC-V core and jump to address | R128, V821 |
| `exec dsp <address>` | Boot the DSP core and jump to address | R128 |
| `checksboot` | Check whether secure boot is enabled | A523/A527/T527, A733, R329 |
| `jtag <pf\|pb>` | Select the JTAG pin group | R329 |

R329 has 128 bytes of eFuse storage. Offsets are byte offsets aligned to four bytes (`0x00` through `0x7c`). Writes permanently set the requested bits. Files are interpreted as little-endian words, with zero padding for a partial last word.

On R329, `exec arm64` uses a CPU0 warm reset. Supply a nonzero, four-byte-aligned entry address. If FEL cannot write the CPU0 reset vector, the command reports an error before requesting the reset.
