<p align="center">
  <h1 align="center">⚡ Smart Energy Terminal</h1>
  <p align="center">
    <strong>智能能源监控终端 | 基于 STM32F407ZGT6 + FreeRTOS + LwIP + Modbus</strong>
  </p>
  <p align="center">
    <img src="https://img.shields.io/badge/MCU-STM32F407ZGT6-blue?style=flat-square" alt="MCU">
    <img src="https://img.shields.io/badge/RTOS-FreeRTOS-green?style=flat-square" alt="RTOS">
    <img src="https://img.shields.io/badge/Protocol-Modbus%20TCP-orange?style=flat-square" alt="Protocol">
    <img src="https://img.shields.io/badge/License-MIT-yellow?style=flat-square" alt="License">
  </p>
</p>



---

## 📖 项目简介

Smart Energy Terminal 是一款面向工业场景的智能能源监控终端，能够实时采集电压、电流、功率等能源数据，通过以太网 Modbus TCP 协议与上位机/SCADA 系统通信，支持本地触摸屏显示和远程 OTA 固件升级。

### 📊 项目进度

**当前阶段**: 系统完善与功能集成
**总体完成度**: 95%
**最后更新**: 2025-12-26
**当前版本**: V2.2

| 模块 | 状态 | 完成度 |
|:-----|:-----|:------:|
| 🏗️ 基础架构 | ✅ 完成 | 100% |
| 🌐 网络通信 | ✅ 完成 | 100% |
| 🔌 硬件驱动 | ✅ 完成 | 100% |
| 📊 数据采集 | ✅ 完成 | 100% |
| 📡 Modbus TCP | ✅ 完成 | 100% |
| 🖥️ GUI 界面 | ✅ 完成 | 100% |
| 💾 数据存储 | ✅ 完成 | 100% |
| 🔄 OTA 升级 | ✅ 完成 | 100% |
| 🛡️ 掉电保护 | ✅ 完成 | 100% |
| 🌐 Web面板 | ✅ 完成 | 100% |

📋 **详细进度**: 查看 [项目完善报告](docs/项目完善报告.md) | [变更日志](CHANGELOG.md)

---

## ✨ 核心特性

| 特性 | 描述 |
|:-----|:-----|
| 🔌 **多参数采集** | 通过 INA226 高精度传感器采集电压、电流、功率，支持滑动平均滤波 |
| 🌐 **Modbus TCP 网关** | 标准工业协议，支持功能码 0x03/0x04/0x06/0x10，可对接主流 SCADA 系统 |
| 📊 **本地触摸屏 GUI** | LCD 实时显示能耗曲线、告警信息，支持参数配置，增量刷新优化 |
| ⚠️ **智能报警** | 过压/欠压/过流/过功率检测，联动继电器自动切断负载，支持阈值动态修改 |
| 💾 **数据持久化** | SPI Flash 存储历史数据，支持 30 天循环覆盖，掉电保护 <0.1% 数据丢失 |
| 🔄 **OTA 远程升级** | HTTP 接口上传固件，CRC32 校验，双分区安全升级，支持 Bootloader |
| 🛡️ **系统可靠性** | 独立看门狗 (IWDG)、PVD 掉电保护、任务栈监控、故障自恢复 |
| 🌐 **Web 管理面板** | 实时数据监控、历史曲线、参数配置、固件升级，支持 WebSocket 推送 |

---

## 🎯 应用场景

- 🏭 **工业配电监控** - 车间/产线电力参数实时监测
- 🏢 **楼宇能源管理** - 分户/分区电能计量与统计
- ☀️ **光伏/储能系统** - 发电量、用电量数据采集
- 🔬 **实验室电源监控** - 精密设备供电状态监测
- 📚 **嵌入式学习项目** - FreeRTOS + LwIP + Modbus 综合实践

---

## 🛠️ 硬件与开发环境

### 硬件清单 (BOM)

| 序号 | 元器件 | 型号/规格 | 数量 | 说明 |
|:---:|:-------|:---------|:---:|:-----|
| 1 | 主控芯片 | STM32F407ZGT6 | 1 | ARM Cortex-M4, 168MHz, 1MB Flash |
| 2 | 以太网 PHY | YT8512C | 1 | RMII 接口，10/100Mbps |
| 3 | 电流传感器 | INA226 | 1 | I2C 接口，高精度电压/电流/功率测量 |
| 4 | SPI Flash | W25Q128 | 1 | 16MB，存储历史数据和固件备份 |
| 5 | LCD 显示屏 | 4.3" TFT | 1 | 8080 并口，800x480 分辨率 |
| 6 | 晶振 | 8MHz + 32.768KHz | 2 | HSE 主时钟 + LSE RTC 时钟 |
| 7 | 继电器模块 | 5V/10A | 1 | 负载控制 |
| 8 | 电源模块 | AMS1117-3.3 | 1 | 5V 转 3.3V 稳压 |

### 开发工具

| 工具 | 版本 | 用途 |
|:----|:-----|:----|
| STM32CubeMX | 6.16.1 | 引脚配置与代码生成 |
| ARM GCC | 10.3+ | 交叉编译工具链 |
| CMake | 3.22+ | 构建系统 |
| Ninja | 1.10+ | 构建加速 |
| OpenOCD | 0.12.0+ | 固件烧录和调试 (配合 DAP-Link) |
| VS Code + clangd | - | 代码编辑与智能补全 |
| Modbus Poll | - | Modbus 调试工具 |

---

## 📐 软件架构

### 项目目录结构

```
Smart_energy_terminals_v2/
├── 📁 .vscode/                   # VS Code 配置
│   ├── c_cpp_properties.json     # IntelliSense 配置
│   ├── cmake-kits.json           # CMake 工具链配置
│   ├── launch.json               # 调试配置
│   ├── tasks.json                # 构建任务
│   └── settings.json             # 编辑器设置
│
├── 📁 .kiro/                     # Kiro IDE 配置
│   └── specs/                    # 项目规范文档
│
├── 📁 cmake/                     # CMake 构建脚本
│   ├── arm-none-eabi.cmake       # GCC 工具链配置
│   └── utils.cmake               # 辅助宏定义
│
├── 📁 src/                       # 🔥 源代码
│   ├── app/                      # 应用层
│   │   ├── inc/                  # 应用头文件
│   │   │   ├── FreeRTOSConfig.h  # FreeRTOS 配置
│   │   │   └── freertos_demo.h   # 任务声明
│   │   ├── main.c                # 主程序入口
│   │   └── tasks/                # FreeRTOS 任务实现
│   │       └── freertos_demo.c   # 示例任务
│   │
│   ├── bsp/                      # 板级支持包
│   │   ├── lcd/                  # LCD 显示驱动
│   │   ├── led/                  # LED 控制
│   │   ├── key/                  # 按键输入
│   │   ├── sram/                 # 外部 SRAM
│   │   ├── timer/                # 定时器 (基本/通用)
│   │   └── ethernet/             # 以太网驱动 (YT8512C)
│   │
│   └── system/                   # 系统层
│       ├── delay/                # 延时函数
│       ├── sys/                  # 系统配置
│       ├── usart/                # 串口驱动
│       ├── startup_stm32f407xx.s # GCC 启动文件
│       ├── stm32f4xx_hal_conf.h  # HAL 库配置
│       ├── stm32f4xx_it.c/h      # 中断处理
│       └── system_stm32f4xx.c    # 系统时钟配置
│
├── 📁 lib/                       # 第三方库
│   ├── CMSIS/                    # ARM CMSIS 标准
│   │   ├── Device/               # STM32F4 设备支持
│   │   └── Include/              # Cortex-M4 核心头文件
│   │
│   ├── HAL_Driver/               # STM32 HAL 驱动库
│   │   ├── Inc/                  # HAL 头文件
│   │   └── Src/                  # HAL 源文件
│   │
│   ├── FreeRTOS/                 # FreeRTOS V10.4.6
│   │   ├── include/              # FreeRTOS 头文件
│   │   ├── portable/             # GCC/ARM_CM4F 移植层
│   │   └── *.c                   # FreeRTOS 核心源文件
│   │
│   ├── LwIP/                     # LwIP V2.1.3 网络协议栈
│   │   ├── src/                  # LwIP 核心代码
│   │   └── arch/                 # FreeRTOS 适配层
│   │       ├── lwip_comm.c/h     # LwIP 通用接口
│   │       ├── ethernetif.c/h    # 以太网接口
│   │       └── lwipopts.h        # LwIP 配置
│   │
│   └── MALLOC/                   # 动态内存管理
│       ├── malloc.c              # 内存池实现
│       └── malloc.h              # 内存管理接口
│
├── 📁 script/                    # 脚本文件
│   ├── stm32f407.ld              # GCC 链接脚本
│   └── flash_official.bat        # 一键烧录脚本
│
├── 📁 docs/                      # 📚 项目文档
│   ├── 进度与状态.md              # 📋 开发进度与任务计划
│   ├── 开发指南.md                # 🔧 环境配置与编译烧录
│   ├── 硬件指南.md                # 🔌 引脚分配与接线参考
│   └── 📁 reports/               # 📊 专项技术报告存档
│
├── 📁 build/                     # 构建输出 (自动生成)
│   ├── *.elf                     # ELF 可执行文件
│   ├── *.hex                     # HEX 固件
│   ├── *.bin                     # BIN 固件
│   └── *.map                     # 内存映射文件
│
├── CMakeLists.txt                # 主构建脚本
├── .gitignore                    # Git 忽略规则
├── README.md                     # 项目说明文档
└── 快速开始.md                    # 快速入门指南
```

**目录说明：**

- **src/**: 所有用户代码，分为应用层、BSP 层、系统层
- **lib/**: 第三方库和中间件（HAL、FreeRTOS、LwIP 等）
- **cmake/**: CMake 构建配置文件
- **script/**: 链接脚本和调试配置
- **docs/**: 项目文档和开发记录
- **build/**: 编译输出（不提交到 Git）

### 分层架构图

```
┌─────────────────────────────────────────────────────────────────┐
│                         应用层 (Application)                     │
│  ┌───────────┐ ┌───────────┐ ┌───────────┐ ┌───────────┐       │
│  │Task_Sensor│ │Task_Modbus│ │ Task_GUI  │ │Task_Monitor│       │
│  │  数据采集  │ │  网络通信  │ │  界面显示  │ │  系统监控  │       │
│  └─────┬─────┘ └─────┬─────┘ └─────┬─────┘ └─────┬─────┘       │
│        │             │             │             │              │
│        └─────────────┴──────┬──────┴─────────────┘              │
│                             ▼                                   │
│              ┌─────────────────────────────┐                    │
│              │   消息队列 / 信号量 / 互斥锁   │                    │
│              └─────────────────────────────┘                    │
├─────────────────────────────────────────────────────────────────┤
│                         中间件层 (Middleware)                    │
│  ┌───────────┐     ┌───────────┐     ┌───────────┐             │
│  │ FreeRTOS  │     │   LwIP    │     │   FatFS   │             │
│  │  V10.4.6  │     │  V2.1.3   │     │   R0.15   │             │
│  └───────────┘     └───────────┘     └───────────┘             │
├─────────────────────────────────────────────────────────────────┤
│                          驱动层 (Drivers)                        │
│  ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐        │
│  │ INA226 │ │W25Q128 │ │  LCD   │ │LAN8720 │ │  BSP   │        │
│  │  I2C   │ │  SPI   │ │  FSMC  │ │  RMII  │ │GPIO/LED│        │
│  └────────┘ └────────┘ └────────┘ └────────┘ └────────┘        │
├─────────────────────────────────────────────────────────────────┤
│                          HAL 层 (STM32 HAL)                      │
│    GPIO │ USART │ I2C │ SPI │ FSMC │ ETH │ TIM │ IWDG │ RCC    │
├─────────────────────────────────────────────────────────────────┤
│                          硬件层 (Hardware)                       │
│                      STM32F407ZGT6 @ 168MHz                      │
│                   1MB Flash │ 192KB SRAM │ FPU                   │
└─────────────────────────────────────────────────────────────────┘
```

### FreeRTOS 任务协作模型

```
                    ┌─────────────────────────────────────────┐
                    │              Task_Monitor               │
                    │         优先级: High │ 周期: 1s         │
                    │      看门狗喂狗 │ 栈监控 │ 故障检测       │
                    └─────────────────────────────────────────┘
                                        │
        ┌───────────────────────────────┼───────────────────────────────┐
        ▼                               ▼                               ▼
┌───────────────┐               ┌───────────────┐               ┌───────────────┐
│  Task_Sensor  │               │  Task_Modbus  │               │   Task_GUI    │
│ 优先级: High  │               │ 优先级: Medium│               │  优先级: Low  │
│  周期: 20ms   │               │  事件驱动     │               │  周期: 50ms   │
└───────┬───────┘               └───────┬───────┘               └───────┬───────┘
        │                               │                               │
        │  ┌─────────────────┐          │                               │
        └─▶│  xQueue_Data    │──────────┴───────────────────────────────┘
           │  传感器数据队列  │
           └─────────────────┘
                    │
                    ▼
           ┌───────────────┐
           │   Task_Log    │
           │ 优先级: Low   │
           │  周期: 60s    │
           └───────────────┘
```

| 任务 | 优先级 | 栈大小 | 周期 | 职责 |
|:----|:------|:------|:----|:----|
| `Task_Sensor` | High (3) | 512 Bytes | 20ms | 读取 INA226，滤波，发送队列 |
| `Task_Modbus` | Medium (2) | 1024 Bytes | 事件驱动 | 监听 TCP:502，处理 Modbus 请求 |
| `Task_GUI` | Low (1) | 2048 Bytes | 50ms | 刷新 LCD，绘制曲线 |
| `Task_Log` | Low (1) | 512 Bytes | 60s | 写入历史数据到 Flash |
| `Task_Monitor` | High (3) | 256 Bytes | 1s | 喂狗，监控栈空间 |

---

## 🔌 接线与引脚

### 以太网接口 (RMII)

| 信号 | STM32 引脚 | YT8512C 引脚 | 说明 |
|:----|:----------|:-------------|:----|
| ETH_REF_CLK | PA1 | REFCLK | 50MHz 参考时钟 |
| ETH_MDIO | PA2 | MDIO | 管理数据 |
| ETH_CRS_DV | PA7 | CRS_DV | 载波侦听 |
| ETH_MDC | PC1 | MDC | 管理时钟 |
| ETH_RXD0 | PC4 | RXD0 | 接收数据 0 |
| ETH_RXD1 | PC5 | RXD1 | 接收数据 1 |
| ETH_TX_EN | PG11 | TXEN | 发送使能 |
| ETH_TXD0 | PG13 | TXD0 | 发送数据 0 |
| ETH_TXD1 | PG14 | TXD1 | 发送数据 1 |
| NRST | PD3 | nRST | 复位 |

### LCD 显示接口 (FSMC 8080)

| 信号 | STM32 引脚 | 说明 |
|:----|:----------|:----|
| D0-D15 | PD14-15, PD0-1, PE7-15 | 16位数据总线 |
| RS (A0) | PD11 (FSMC_A16) | 数据/命令选择 |
| CS | PD7 (FSMC_NE1) | 片选 |
| WR | PD5 (FSMC_NWE) | 写使能 |
| RD | PD4 (FSMC_NOE) | 读使能 |
| RST | - | 复位 (可接 GPIO) |
| BL | PB1 | 背光控制 (PWM) |

### 传感器与控制接口

<table>
<tr>
<th>模块</th>
<th>接口</th>
<th>引脚</th>
<th>说明</th>
</tr>
<tr>
<td rowspan="2"><strong>INA226</strong><br>电流传感器</td>
<td rowspan="2">I2C1</td>
<td>PB6</td>
<td>SCL 时钟</td>
</tr>
<tr>
<td>PB7</td>
<td>SDA 数据</td>
</tr>
<tr>
<td rowspan="4"><strong>W25Q128</strong><br>SPI Flash</td>
<td rowspan="4">SPI1</td>
<td>PA4</td>
<td>CS 片选</td>
</tr>
<tr>
<td>PA5</td>
<td>SCK 时钟</td>
</tr>
<tr>
<td>PA6</td>
<td>MISO 主入从出</td>
</tr>
<tr>
<td>PA7</td>
<td>MOSI 主出从入</td>
</tr>
<tr>
<td rowspan="2"><strong>USART1</strong><br>调试串口</td>
<td rowspan="2">USART</td>
<td>PA9</td>
<td>TX 发送</td>
</tr>
<tr>
<td>PA10</td>
<td>RX 接收</td>
</tr>
<tr>
<td><strong>LED_STATUS</strong></td>
<td>GPIO</td>
<td>PF9</td>
<td>运行状态指示灯</td>
</tr>
<tr>
<td><strong>LED_ALARM</strong></td>
<td>GPIO</td>
<td>PF10</td>
<td>报警指示灯</td>
</tr>
<tr>
<td><strong>RELAY</strong></td>
<td>GPIO</td>
<td>PG0</td>
<td>继电器控制</td>
</tr>
</table>

---

## 📡 Modbus 寄存器映射

> 完整协议文档请参考: [Modbus通信协议.md](docs/Modbus通信协议.md)

### 输入寄存器 (只读, 功能码 0x04)

| 地址 | 数据类型 | 名称 | 单位 | 描述 |
|:---:|:--------|:----|:---:|:----|
| 40001-40002 | Float32 | Voltage | V | 实时电压 |
| 40003-40004 | Float32 | Current | A | 实时电流 |
| 40005-40006 | Float32 | Power | W | 实时功率 |
| 40007-40008 | Float32 | Energy | kWh | 累计电能 |
| 40009 | UINT16 | AlarmStatus | - | 报警状态位 (见下表) |
| 40010 | UINT16 | RelayStatus | - | 继电器状态 (0=断开, 1=闭合) |
| 40011 | UINT16 | DeviceStatus | - | 设备状态 |
| 40012-40013 | UINT32 | Uptime | s | 运行时间 |

### 保持寄存器 (可读写, 功能码 0x03/0x06/0x10)

| 地址 | 数据类型 | 名称 | 默认值 | 描述 |
|:---:|:--------|:----|:-----:|:----|
| 40101-40102 | Float32 | OverVoltageThreshold | 260.0 | 过压阈值 (V) |
| 40103-40104 | Float32 | UnderVoltageThreshold | 180.0 | 欠压阈值 (V) |
| 40105-40106 | Float32 | OverCurrentThreshold | 20.0 | 过流阈值 (A) |
| 40107-40108 | Float32 | OverPowerThreshold | 5000.0 | 过功率阈值 (W) |
| 40109 | UINT16 | RelayControl | 0 | 继电器控制 (0=断开, 1=闭合) |
| 40110 | UINT16 | AlarmEnable | 0xFFFF | 报警使能位 |
| 40111 | UINT16 | SampleInterval | 20 | 采样间隔 (ms) |
| 40112 | UINT16 | LogInterval | 60 | 记录间隔 (s) |

### 报警状态位定义

| Bit | 名称 | 描述 |
|:---:|:----|:----|
| 0 | OV | 过压报警 |
| 1 | UV | 欠压报警 |
| 2 | OC | 过流报警 |
| 3 | OP | 过功率报警 |
| 4 | SENSOR_ERR | 传感器故障 |
| 5 | FLASH_ERR | Flash 故障 |
| 6 | NET_ERR | 网络故障 |
| 7-15 | Reserved | 保留 |

### 支持的功能码

| 功能码 | 名称 | 描述 |
|:-----:|:----|:----|
| 0x03 | Read Holding Registers | 读保持寄存器 |
| 0x04 | Read Input Registers | 读输入寄存器 |
| 0x06 | Write Single Register | 写单个寄存器 |
| 0x10 | Write Multiple Registers | 写多个寄存器 |

---

## 🚀 快速开始

### 1. 克隆仓库

```bash
git clone https://github.com/your-username/Smart_energy_terminals.git
cd Smart_energy_terminals
```

### 2. 安装工具链

```bash
# Windows (使用 Scoop)
scoop install gcc-arm-none-eabi cmake ninja

# Ubuntu/Debian
sudo apt install gcc-arm-none-eabi cmake ninja-build

# macOS
brew install --cask gcc-arm-embedded
brew install cmake ninja
```

### 3. 编译项目

```bash
# 配置 (Debug 模式)
cmake --preset Debug

# 编译
cmake --build build/Debug

# 或使用 Ninja
cd build/Debug && ninja
```

### 4. 烧录固件

```bash
# 方法 1: 使用 OpenOCD + DAP-Link (推荐)
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg \
        -c "adapter speed 1000" \
        -c "program build/Debug/SmartEnergy_Monitor.elf verify reset exit"

# 方法 2: 使用 VS Code 任务 (Ctrl+Shift+B)
# 选择 "Flash (DAP-Link)" 任务

# 方法 3: 使用一键烧录脚本
script/flash_official.bat
```

**详细烧录指南**: 查看 [OpenOCD使用指南](docs/OpenOCD使用指南.md)

### 5. 启动 Web 管理面板 (可选)

项目包含基于 Node.js 的 Web 管理面板，提供更友好的用户界面：

```bash
# 进入 web 目录
cd web

# 安装依赖 (首次运行)
npm install

# 启动服务器
npm start

# 访问浏览器
# http://localhost:8080
```

**Web 功能：**
- 实时能耗数据监控
- 历史曲线图表展示
- Modbus 寄存器读写
- 继电器控制
- OTA 固件上传
- 报警阈值配置

> 详细文档: [Web面板使用指南](docs/Web面板使用指南.md)

### 6. 验证运行

1. 连接串口 (115200, 8N1)，观察启动日志
2. 配置电脑 IP 为 `192.168.1.x` 网段
3. `ping 192.168.1.100` 验证网络连通
4. 使用 Modbus Poll 连接 `192.168.1.100:502` 读取数据
5. 访问 Web 面板 `http://192.168.1.100:8080` 进行管理

---

## 🔧 高级功能

### OTA 固件升级

系统支持通过 HTTP 接口进行远程固件升级：

```bash
# 上传固件
curl -X POST http://192.168.1.100:8080/firmware \
     -F "file=@build/Release/Smart_energy_terminals.bin"
```

**升级流程：**

```
┌─────────┐    HTTP POST    ┌─────────┐    写入备份区    ┌─────────┐
│  上位机  │ ──────────────▶ │  设备   │ ──────────────▶ │ W25Q128 │
└─────────┘                 └────┬────┘                 └─────────┘
                                 │
                                 ▼ CRC32 校验通过
                           ┌─────────┐
                           │ 设置升级 │
                           │  标志位  │
                           └────┬────┘
                                │
                                ▼ 软件复位
                           ┌─────────┐
                           │Bootloader│
                           │ 复制固件 │
                           └────┬────┘
                                │
                                ▼
                           ┌─────────┐
                           │ 跳转执行 │
                           │ 新固件   │
                           └─────────┘
```

**Flash 分区：**

| 区域 | 起始地址 | 大小 | 用途 |
|:----|:--------|:-----|:----|
| Bootloader | 0x08000000 | 32KB | 引导程序 |
| Application | 0x08008000 | 480KB | 主程序 |
| Config | 0x08078000 | 32KB | 配置数据 |

### 数据导出

历史数据存储在 W25Q128 Flash 中，支持以下导出方式：

**1. Modbus 批量读取**

```python
# Python 示例
from pymodbus.client import ModbusTcpClient

client = ModbusTcpClient('192.168.1.100', port=502)
# 读取历史数据寄存器
result = client.read_holding_registers(address=50001, count=100)
```

**2. HTTP 接口下载**

```bash
# 下载 CSV 格式历史数据
curl http://192.168.1.100:8080/data/export?format=csv -o history.csv
```

**数据格式：**

```csv
timestamp,voltage,current,power,energy,alarm
1702800000,220.5,5.2,1146.6,12.5,0x0000
1702800060,221.0,5.1,1127.1,12.52,0x0000
...
```

---

## 📊 性能指标

| 指标 | 数值 | 说明 |
|:----|:-----|:----|
| 采样率 | 50 SPS | INA226 默认配置 |
| 电压精度 | ±0.1% | 满量程 |
| 电流精度 | ±0.1% | 满量程 |
| Modbus 响应 | < 10ms | 局域网环境 |
| LCD 刷新率 | 20 FPS | 全屏刷新 |
| 数据存储 | 30 天 | 1分钟间隔 |
| 系统启动 | < 2s | 从上电到正常运行 |

---

## 🧪 测试

### 单元测试

```bash
# 运行单元测试 (需要 Unity 测试框架)
cmake --build build/Debug --target test
```

### 压力测试

```python
# Modbus 压力测试脚本
import time
from pymodbus.client import ModbusTcpClient

client = ModbusTcpClient('192.168.1.100', port=502)
client.connect()

for i in range(10000):
    result = client.read_holding_registers(address=40001, count=10)
    if result.isError():
        print(f"Error at iteration {i}")
        break
    time.sleep(0.01)  # 100 requests/second

client.close()
```

---

## 📚 项目文档

> 📖 **完整文档索引**: [docs/README.md](docs/README.md) | [docs/docs_index.md](docs/docs_index.md)

### 🚀 快速入门

| 文档 | 说明 | 适用对象 |
|:----|:----|:---------|
| [📖 文档中心](docs/README.md) | **完整文档导航和索引** | 所有用户 |
| [📋 文档总览](docs/docs_index.md) | 按角色/主题分类的文档指南 | 所有用户 |
| [📊 进度与状态](docs/进度与状态.md) | 项目开发进度和阶段完成情况 | 项目经理、开发者 |
| [📝 变更日志](docs/CHANGELOG.md) | 版本历史记录 | 所有用户 |

### 👥 用户文档

| 文档 | 说明 | 适用对象 |
|:----|:----|:---------|
| [🌐 Web面板使用指南](docs/Web面板使用指南.md) | Web管理界面完整使用教程 | 终端用户 |
| [🔧 故障排查指南](docs/故障排查指南.md) | 常见问题诊断与解决方案 | 所有用户 |
| [📡 Modbus通信协议](docs/Modbus通信协议.md) | Modbus TCP协议详细说明 | 集成工程师 |
| [🔌 API参考文档](docs/API参考文档.md) | Modbus/Web API完整参考 | 开发者、集成工程师 |
| [⚡ 硬件指南](docs/硬件指南.md) | 硬件规格和引脚定义 | 硬件工程师 |
| [🔌 硬件接线详情](docs/硬件接线详情.html) | 详细接线图和说明 | 硬件工程师 |

### 👨‍💻 开发者文档

| 文档 | 说明 | 适用对象 |
|:----|:----|:---------|
| [🛠️ 开发指南](docs/开发指南.md) | 开发环境配置、编译烧录、调试技巧 | 开发者 |
| [🏗️ 架构升级建议](docs/架构升级建议.md) | 系统架构优化方案（三阶段实施计划） | 架构师、资深开发者 |
| [💾 数据存储与掉电保护设计说明](docs/数据存储与掉电保护设计说明.md) | Flash存储机制和PVD掉电保护 | 嵌入式开发者 |
| [🔄 OTA功能改进建议](docs/OTA功能改进建议.md) | OTA升级优化方案 | 固件开发者 |
| [🖥️ GUI优化报告](docs/GUI优化报告.md) | LCD波形刷新性能优化 | UI开发者 |
| [✨ 项目完善报告](docs/项目完善报告.md) | V2.2版本改进总结 | 开发者 |

### 📊 技术报告

| 文档 | 说明 |
|:----|:----|
| [📂 技术报告合集](docs/reports/) | 包含内存优化、时序修复、硬件配置等专项报告 |

**专题报告**：
- [迁移总结](docs/reports/迁移总结.md) - V1到V2代码迁移经验总结
- [诊断问题分析](docs/reports/诊断问题分析.md) - 问题诊断方法论
- [验证清单](docs/reports/验证清单.md) - 功能测试验证清单
- [内存优化报告](docs/reports/内存优化报告.md) - RAM使用优化方案
- [构建成功报告](docs/reports/构建成功报告.md) - CMake构建系统配置
- [阶段5完成报告](docs/reports/阶段5完成报告.md) - Modbus功能开发总结
- [队列时序问题修复报告](docs/reports/队列时序问题修复报告.md) - FreeRTOS队列问题分析
- [硬件配置验证报告](docs/reports/硬件配置验证报告.md) - 硬件配置验证记录
- [继电器专题指南](docs/reports/继电器专题指南.md) - 继电器控制专题

### 技术资料

| 资源 | 链接 |
|:----|:----|
| STM32F407 参考手册 | [RM0090](https://www.st.com/resource/en/reference_manual/rm0090-stm32f405415-stm32f407417-stm32f427437-and-stm32f429439-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) |
| INA226 数据手册 | [TI INA226](https://www.ti.com/lit/ds/symlink/ina226.pdf) |
| W25Q128 数据手册 | [Winbond W25Q128](https://www.winbond.com/resource-files/w25q128jv%20revf%2003272018%20plus.pdf) |
| YT8512C 数据手册 | [Motorcomm YT8512C](http://www.motorcomm.com/product/yt8512c) |
| Modbus 协议规范 | [Modbus.org](https://modbus.org/specs.php) |
| FreeRTOS 文档 | [FreeRTOS.org](https://www.freertos.org/Documentation/RTOS_book.html) |
| LwIP Wiki | [LwIP Wiki](https://lwip.fandom.com/wiki/LwIP_Wiki) |

---

## 📄 许可证

本项目采用 [MIT License](LICENSE) 开源许可证。

---

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 提交 Pull Request

---

<p align="center">
  <sub>Made with ❤️ for embedded developers</sub>
</p>
