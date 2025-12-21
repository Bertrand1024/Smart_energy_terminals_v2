# OpenOCD 使用指南

## 🚀 快速开始

### 方法 1: 一键烧录脚本（推荐）⭐

双击运行：
```bash
script\flash_official.bat
```

脚本会自动：
- ✅ 检查固件文件
- ✅ 尝试标准速度（1000 kHz）
- ✅ 失败后自动切换低速（100 kHz）
- ✅ 显示详细错误信息

### 方法 2: VS Code 任务

按 `Ctrl+Shift+P` → "Tasks: Run Task" → 选择：

| 任务 | 速度 | 说明 |
|:-----|:-----|:-----|
| **Flash (DAP-Link Official)** | 1000 kHz | 标准速度 ⭐ |
| **Flash (DAP-Link Slow)** | 100 kHz | 低速模式 |
| **Flash (DAP-Link Fast)** | 4000 kHz | 高速模式 |

### 方法 3: 命令行

**标准烧录**:
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 1000" -c "program build/SmartEnergy_Monitor.elf verify reset exit"
```

**低速烧录**（连接不稳定时）:
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 100" -c "program build/SmartEnergy_Monitor.elf verify reset exit"
```

---

## 📊 速度选择

| 速度 | 烧录时间 | 稳定性 | 适用场景 |
|:-----|:--------|:------|:--------|
| 100 kHz | ~60s | ⭐⭐⭐⭐⭐ | 故障排查、长线缆 |
| 1000 kHz | ~8s | ⭐⭐⭐⭐ | 日常开发（推荐）✅ |
| 2000 kHz | ~4s | ⭐⭐⭐ | 快速开发 |
| 4000 kHz | ~2s | ⭐⭐ | 高速调试、短线缆 |

---

## 🔧 故障排查

### 错误 1: "Error: Error connecting DP: cannot read IDR"

**原因**: SWD 通信失败

**解决方案**:
1. **降低速度**
   ```bash
   openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 100" -c "program build/SmartEnergy_Monitor.elf verify reset exit"
   ```

2. **检查硬件连接**
   - USB 连接正常
   - SWD 线缆连接正确（SWDIO, SWCLK, GND）
   - 开发板供电正常

3. **手动复位**
   - 按住开发板 RESET 按钮
   - 运行 OpenOCD 命令
   - 看到 "Interface ready" 后释放 RESET

### 错误 2: "Error: unable to open CMSIS-DAP device"

**原因**: 调试器未连接或驱动未安装

**解决方案**:
1. 检查 USB 连接
2. 重新插拔调试器
3. 检查设备管理器中是否有 CMSIS-DAP 设备
4. 安装/更新驱动

### 错误 3: "Error: timed out while waiting for target halted"

**原因**: 芯片无法停止运行

**解决方案**:
1. 使用低速模式
2. 检查芯片是否进入低功耗模式
3. 尝试擦除 Flash

---

## 🔌 硬件连接

### SWD 接线

```
CMSIS-DAP          STM32F407ZGT6
---------          -------------
SWDIO    -------->  PA13 (SWDIO)
SWCLK    -------->  PA14 (SWCLK)
GND      -------->  GND
VCC      -------->  3.3V (可选)
NRST     -------->  NRST (可选)
```

### 连接检查清单

- [ ] USB 连接到 PC
- [ ] SWD 线缆连接正确
- [ ] 开发板供电正常（LED 亮）
- [ ] 调试器驱动已安装

---

## 📝 常用命令

### 烧录固件
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "program build/SmartEnergy_Monitor.elf verify reset exit"
```

### 擦除芯片
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "init; reset halt; flash erase_sector 0 0 last; shutdown"
```

### 读取芯片信息
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "init; targets; mdw 0x1FFF7A10 3; shutdown"
```

### 启动 GDB 调试
```bash
# 终端 1: 启动 OpenOCD 服务器
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg

# 终端 2: 连接 GDB
arm-none-eabi-gdb build/SmartEnergy_Monitor.elf
(gdb) target extended-remote localhost:3333
(gdb) monitor reset halt
(gdb) load
(gdb) continue
```

---

## 💡 使用技巧

### 1. 自动选择最佳速度

使用 `flash_official.bat` 脚本，它会自动尝试不同速度。

### 2. 批量烧录

创建批处理脚本：
```batch
@echo off
for /L %%i in (1,1,10) do (
    echo Flashing device %%i...
    openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "program build/SmartEnergy_Monitor.elf verify reset exit"
    echo Please connect next device...
    pause
)
```

### 3. 调试时提高速度

调试时可以使用更高速度：
```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "adapter speed 4000"
```

---

## 📚 官方配置文件

OpenOCD 使用的官方配置文件位于安装目录：

```
C:\Program Files\OpenOCD\share\openocd\scripts\
├── interface\
│   └── cmsis-dap.cfg          # CMSIS-DAP 调试器配置
└── target\
    └── stm32f4x.cfg           # STM32F4 系列配置
```

这些配置文件由 OpenOCD 团队维护，支持所有 STM32F4 系列芯片。

---

## 🆘 获取帮助

如果以上方法都无法解决问题：

1. **查看详细日志**
   ```bash
   openocd -d3 -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg -c "init; targets; shutdown" > openocd.log 2>&1
   ```

2. **使用 STM32CubeProgrammer**
   - 下载 [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html)
   - 使用 "Connect under reset" 选项
   - 验证硬件是否正常

3. **社区支持**
   - [OpenOCD 官方论坛](http://openocd.org/discussion/)
   - [STM32 中文社区](https://www.stmcu.org.cn/)

---

**最后更新**: 2025-12-21  
**文档版本**: v1.0
