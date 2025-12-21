# Design Document: CMake项目重构

## Overview

本设计文档详细描述了将STM32F407嵌入式项目从Keil MDK构建系统迁移到CMake + arm-none-eabi-gcc + Ninja + OpenOCD的完整方案。重构后的项目将具有清晰的分层架构、跨平台构建能力和现代化的开发体验。

## Architecture

### 目标项目结构

```
SmartEnergy_Monitor/
├── .vscode/                    # VS Code 配置
│   ├── c_cpp_properties.json   # Clang语义分析配置
│   ├── launch.json             # OpenOCD调试配置
│   ├── tasks.json              # Ninja构建任务
│   └── settings.json           # 编辑器设置
├── cmake/                      # CMake辅助脚本
│   ├── arm-none-eabi.cmake     # 交叉编译工具链
│   └── utils.cmake             # 自定义宏
├── build/                      # 构建输出 (自动生成)
├── src/                        # 源代码
│   ├── app/                    # 业务应用层
│   │   ├── main.c
│   │   ├── tasks/              # FreeRTOS任务
│   │   └── inc/
│   ├── bsp/                    # 板级支持包
│   │   ├── lcd/
│   │   ├── ethernet/
│   │   ├── key/
│   │   ├── led/
│   │   ├── sram/
│   │   ├── timer/
│   │   └── include/
│   ├── drivers/                # 设备驱动 (预留)
│   │   └── include/
│   └── system/                 # 系统级代码
│       ├── startup_stm32f407xx.s
│       ├── system_stm32f4xx.c
│       ├── stm32f4xx_it.c
│       ├── delay/
│       ├── sys/
│       └── usart/
├── lib/                        # 第三方库
│   ├── HAL_Driver/
│   ├── CMSIS/
│   ├── FreeRTOS/
│   ├── LwIP/
│   └── MALLOC/
├── script/                     # 脚本文件
│   ├── stm32f407.ld
│   └── openocd.cfg
├── CMakeLists.txt
└── README.md
```

### 分层架构说明

```mermaid
graph TB
    subgraph "Application Layer"
        APP[src/app/]
        TASKS[tasks/]
    end
    
    subgraph "BSP Layer"
        BSP[src/bsp/]
        LCD[lcd/]
        ETH[ethernet/]
        KEY[key/]
    end
    
    subgraph "System Layer"
        SYS[src/system/]
        STARTUP[startup]
        IT[interrupts]
        DELAY[delay]
    end
    
    subgraph "Libraries"
        HAL[HAL_Driver]
        CMSIS[CMSIS]
        RTOS[FreeRTOS]
        LWIP[LwIP]
    end
    
    APP --> BSP
    APP --> RTOS
    APP --> LWIP
    BSP --> HAL
    BSP --> SYS
    SYS --> HAL
    SYS --> CMSIS
    HAL --> CMSIS
```

## Components and Interfaces

### 1. 文件迁移映射表

| 原路径 | 新路径 | 说明 |
|--------|--------|------|
| `User/main.c` | `src/app/main.c` | 程序入口 |
| `User/freertos_demo.c` | `src/app/tasks/freertos_demo.c` | FreeRTOS任务 |
| `User/freertos_demo.h` | `src/app/inc/freertos_demo.h` | 任务头文件 |
| `User/stm32f4xx_it.c` | `src/system/stm32f4xx_it.c` | 中断服务 |
| `User/stm32f4xx_it.h` | `src/system/stm32f4xx_it.h` | 中断头文件 |
| `User/stm32f4xx_hal_conf.h` | `src/system/stm32f4xx_hal_conf.h` | HAL配置 |
| `User/FreeRTOSConfig.h` | `src/app/inc/FreeRTOSConfig.h` | FreeRTOS配置 |
| `Drivers/BSP/LCD/*` | `src/bsp/lcd/*` | LCD驱动 |
| `Drivers/BSP/ETHERNET/*` | `src/bsp/ethernet/*` | 以太网驱动 |
| `Drivers/BSP/KEY/*` | `src/bsp/key/*` | 按键驱动 |
| `Drivers/BSP/LED/*` | `src/bsp/led/*` | LED驱动 |
| `Drivers/BSP/SRAM/*` | `src/bsp/sram/*` | SRAM驱动 |
| `Drivers/BSP/TIMER/*` | `src/bsp/timer/*` | 定时器驱动 |
| `Drivers/SYSTEM/delay/*` | `src/system/delay/*` | 延时函数 |
| `Drivers/SYSTEM/sys/*` | `src/system/sys/*` | 系统函数 |
| `Drivers/SYSTEM/usart/*` | `src/system/usart/*` | 串口驱动 |
| `Drivers/STM32F4xx_HAL_Driver/*` | `lib/HAL_Driver/*` | HAL库 |
| `Drivers/CMSIS/*` | `lib/CMSIS/*` | CMSIS库 |
| `Middlewares/FreeRTOS/*` | `lib/FreeRTOS/*` | FreeRTOS |
| `Middlewares/lwip/*` | `lib/LwIP/*` | lwIP协议栈 |
| `Middlewares/MALLOC/*` | `lib/MALLOC/*` | 内存管理 |

### 2. 需要删除的文件

| 文件/目录 | 原因 |
|-----------|------|
| `Projects/MDK-ARM/` | Keil工程文件，不再需要 |
| `Output/` | Keil输出目录 |
| `keilkill.bat` | Keil清理脚本 |
| `Middlewares/USMART/` | 调试工具，可选删除 |
| `*.uvoptx`, `*.uvprojx` | Keil项目文件 |

### 3. 需要新建的文件

| 文件 | 用途 |
|------|------|
| `CMakeLists.txt` | 主构建脚本 |
| `cmake/arm-none-eabi.cmake` | 工具链定义 |
| `cmake/utils.cmake` | CMake辅助宏 |
| `script/stm32f407.ld` | GCC链接脚本 |
| `script/openocd.cfg` | OpenOCD配置 |
| `src/system/startup_stm32f407xx.s` | GCC格式启动文件 |
| `.vscode/c_cpp_properties.json` | Clang配置 |
| `.vscode/tasks.json` | 构建任务 |
| `.vscode/launch.json` | 调试配置 |
| `.vscode/settings.json` | 编辑器设置 |

## Data Models

### CMake工具链配置 (arm-none-eabi.cmake)

```cmake
# 工具链定义
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m4)

# 编译器路径 (用户需根据实际安装路径修改)
set(TOOLCHAIN_PREFIX arm-none-eabi-)

set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_OBJCOPY ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_OBJDUMP ${TOOLCHAIN_PREFIX}objdump)
set(CMAKE_SIZE ${TOOLCHAIN_PREFIX}size)

# 编译选项
set(CPU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
set(CMAKE_C_FLAGS "${CPU_FLAGS} -fdata-sections -ffunction-sections -Wall")
set(CMAKE_ASM_FLAGS "${CPU_FLAGS} -x assembler-with-cpp")
set(CMAKE_EXE_LINKER_FLAGS "-Wl,--gc-sections -specs=nano.specs -specs=nosys.specs")
```

### 链接脚本配置 (stm32f407.ld)

```ld
/* STM32F407VET6 内存布局 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
    RAM (xrw)   : ORIGIN = 0x20000000, LENGTH = 128K
    CCMRAM (rw) : ORIGIN = 0x10000000, LENGTH = 64K
}

/* 堆栈配置 */
_Min_Heap_Size = 0x200;
_Min_Stack_Size = 0x400;
```

### OpenOCD配置 (openocd.cfg)

```tcl
# DAP-Link 接口配置
source [find interface/cmsis-dap.cfg]

# STM32F4 目标配置
source [find target/stm32f4x.cfg]

# 复位配置
reset_config srst_only srst_nogate
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system-essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*

由于本项目是构建系统重构，主要涉及文件迁移和配置文件创建，大部分验证需要通过实际构建和运行来完成。以下是可验证的属性：

Property 1: 目录结构完整性
*For any* 重构后的项目，所有必需的顶层目录（.vscode、cmake、src、lib、script）SHALL 存在
**Validates: Requirements 1.1**

Property 2: 源文件迁移完整性
*For any* 原项目中的源文件，在新项目中 SHALL 存在对应的迁移文件
**Validates: Requirements 4.1-4.9**

Property 3: 配置文件有效性
*For any* JSON配置文件（c_cpp_properties.json、tasks.json、launch.json），SHALL 是有效的JSON格式
**Validates: Requirements 3.1-3.3**

## Error Handling

### 常见问题及解决方案

1. **工具链未找到**
   - 确保arm-none-eabi-gcc已安装并添加到PATH
   - 或在arm-none-eabi.cmake中指定完整路径

2. **链接错误**
   - 检查链接脚本中的内存地址是否正确
   - 确保启动文件格式正确（GCC汇编语法）

3. **头文件找不到**
   - 检查CMakeLists.txt中的include_directories
   - 更新源文件中的#include路径

4. **OpenOCD连接失败**
   - 确认DAP-Link驱动已正确安装
   - 检查openocd.cfg中的接口配置

## Testing Strategy

### 验证方法

1. **构建验证**
   ```bash
   mkdir build && cd build
   cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake ..
   ninja
   ```
   - 验证编译无错误
   - 验证生成.hex和.bin文件

2. **下载验证**
   ```bash
   openocd -f script/openocd.cfg -c "program build/SmartEnergy_Monitor.hex verify reset exit"
   ```
   - 验证固件成功烧录

3. **功能验证**
   - LED闪烁正常
   - LCD显示正常
   - 网络功能正常

### 头文件路径更新说明

重构后需要更新源文件中的#include路径。主要变更：

| 原路径 | 新路径 |
|--------|--------|
| `"./SYSTEM/sys/sys.h"` | `"sys/sys.h"` |
| `"./SYSTEM/usart/usart.h"` | `"usart/usart.h"` |
| `"./SYSTEM/delay/delay.h"` | `"delay/delay.h"` |
| `"./BSP/LED/led.h"` | `"bsp/led/led.h"` |
| `"./BSP/LCD/lcd.h"` | `"bsp/lcd/lcd.h"` |
| `"./BSP/KEY/key.h"` | `"bsp/key/key.h"` |
| `"./BSP/SRAM/sram.h"` | `"bsp/sram/sram.h"` |
| `"./BSP/ETHERNET/ethernet.h"` | `"bsp/ethernet/ethernet.h"` |
| `"./MALLOC/malloc.h"` | `"malloc.h"` |
| `"./USMART/usmart.h"` | 删除或保留 |
