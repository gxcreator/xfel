# jtag

使能芯片的 JTAG 调试接口。

## 用法

```shell
xfel jtag
```

## 说明

该命令配置芯片的相关引脚与寄存器，开启 JTAG 调试功能，便于通过 JTAG 调试器（如 J-Link、ST-Link）连接调试。

R329 默认使用 SD 卡接口的 PF0、PF5、PF3、PF1（依次为 TMS、TCK、TDO、TDI）。也可使用 `xfel extra jtag pb` 将这四个信号依次映射到 PB0、PB1、PB2、PB3。

并非所有芯片都支持该命令，若不支持将提示相应信息。
