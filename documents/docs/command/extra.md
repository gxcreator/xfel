# extra

执行芯片特定的扩展命令。不同芯片提供的扩展命令不同。

## 用法

```shell
xfel extra [...]
```

## 说明

`extra` 命令用于执行各芯片自定义的功能，如 efuse 读写、多核引导、安全启动检测等。具体可用的子命令取决于当前连接的芯片。执行不带参数的 `xfel extra` 时，芯片会打印其支持的扩展命令用法。

### 常见扩展命令

| 子命令 | 说明 | 支持芯片（部分） |
|--------|------|------------------|
| `efuse dump` | 转储全部 efuse 信息 | D1/F133、R329、R528/T113、V821、V851/V853、A523/A527/T527、T153、R128、V3s/S3、A40i/R40、F101 等 |
| `efuse read32 <offset>` | 读取 efuse 的 32 位值 | 同上 |
| `efuse write32 <offset> <value>` | 写入 efuse 的 32 位值 | 同上 |
| `efuse write <offset> <file>` | 将文件写入 efuse | 同上 |
| `exec arm64 <address>` | 引导 ARM64 核并跳转执行 | A523/A527/T527、R329 |
| `exec riscv <address>` | 引导 RISC-V 核并跳转执行 | R128、V821 |
| `exec dsp <address>` | 引导 DSP 核并跳转执行 | R128 |
| `checksboot` | 检测安全启动是否启用 | A523/A527/T527、A733、R329 |
| `jtag <pf\|pb>` | 选择 JTAG 引脚组 | R329 |

R329 的 eFuse 容量为 128 字节。偏移量以字节为单位，必须为 4 的倍数（`0x00` 至 `0x7c`）。写入操作只永久置位指定的位；文件按小端序处理，末尾不足一个字的部分补零。

R329 的 `exec arm64` 通过热复位 CPU0 启动。入口地址必须非零且按 4 字节对齐。若 FEL 无法写入 CPU0 复位向量，命令将报错并停止，不会请求复位。
