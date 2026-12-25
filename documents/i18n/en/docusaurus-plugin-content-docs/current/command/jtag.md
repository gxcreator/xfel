# jtag

Enable the chip's JTAG debug interface.

## Usage

```shell
xfel jtag
```

## Description

Configures the chip's pins and registers to enable JTAG debugging, so a JTAG debugger (such as J-Link, ST-Link) can be attached.

R329 uses the SD pins PF0, PF5, PF3 and PF1 for TMS, TCK, TDO and TDI respectively. `xfel extra jtag pb` routes those signals to PB0, PB1, PB2 and PB3 instead.

Not all chips support this command; if unsupported, a corresponding message is printed.
