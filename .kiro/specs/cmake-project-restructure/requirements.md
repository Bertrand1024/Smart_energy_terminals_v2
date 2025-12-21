# Requirements Document

## Introduction

本规范定义了将现有STM32F407嵌入式项目从Keil MDK构建系统重构为CMake + arm-none-eabi-gcc + Ninja + OpenOCD + Clang语义分析的现代化构建系统的需求。项目名称为SmartEnergy_Monitor，目标是建立清晰的分层架构，支持跨平台开发和调试。

## Glossary

- **SmartEnergy_Monitor**: 重构后的项目名称
- **arm-none-eabi-gcc**: ARM Cortex-M系列MCU的交叉编译工具链
- **Ninja**: 高速构建系统，作为CMake的后端生成器
- **OpenOCD**: 开源片上调试器，用于下载和调试固件
- **DAP-Link**: 调试适配器协议，用于连接调试器和目标板
- **Clang**: LLVM编译器前端，提供语义分析和代码补全
- **BSP**: Board Support Package，板级支持包
- **HAL**: Hardware Abstraction Layer，硬件抽象层
- **CMSIS**: Cortex Microcontroller Software Interface Standard
- **FreeRTOS**: 实时操作系统
- **lwIP**: 轻量级TCP/IP协议栈
- **Linker Script**: 链接脚本，定义内存布局

## Requirements

### Requirement 1: 项目目录结构重组

**User Story:** As a 嵌入式开发者, I want 清晰分层的项目目录结构, so that 代码组织更加模块化且易于维护。

#### Acceptance Criteria

1. THE SmartEnergy_Monitor项目 SHALL 包含以下顶层目录：.vscode、cmake、build、src、lib、script
2. THE src目录 SHALL 包含四个子目录：app（业务应用层）、bsp（板级支持包）、drivers（设备驱动）、system（系统级代码）
3. THE lib目录 SHALL 包含所有第三方库：HAL_Driver、CMSIS、FreeRTOS、LwIP
4. THE script目录 SHALL 包含链接脚本stm32f407.ld和OpenOCD配置文件openocd.cfg

### Requirement 2: CMake构建系统配置

**User Story:** As a 嵌入式开发者, I want 使用CMake作为构建系统, so that 项目可以跨平台构建且易于配置。

#### Acceptance Criteria

1. THE 项目根目录 SHALL 包含主CMakeLists.txt文件，定义项目名称、编译器设置和子目录包含
2. THE cmake目录 SHALL 包含arm-none-eabi.cmake工具链文件，定义交叉编译器路径和编译选项
3. WHEN 执行cmake配置命令 THEN CMake SHALL 正确识别arm-none-eabi-gcc工具链
4. THE CMake配置 SHALL 支持Ninja作为构建生成器
5. THE CMake配置 SHALL 生成.hex和.bin固件输出文件

### Requirement 3: VS Code开发环境配置

**User Story:** As a 嵌入式开发者, I want VS Code配置文件支持代码补全和调试, so that 开发体验与专业IDE相当。

#### Acceptance Criteria

1. THE .vscode/c_cpp_properties.json SHALL 配置Clang语义分析引擎和正确的头文件包含路径
2. THE .vscode/tasks.json SHALL 定义Ninja构建任务和清理任务
3. THE .vscode/launch.json SHALL 配置OpenOCD调试器连接DAP-Link适配器
4. WHEN 开发者在VS Code中编辑代码 THEN Clang SHALL 提供准确的语义跳转和代码补全

### Requirement 4: 源文件迁移映射

**User Story:** As a 嵌入式开发者, I want 明确的文件迁移映射关系, so that 重构过程不会遗漏任何源文件。

#### Acceptance Criteria

1. THE User/main.c SHALL 迁移至src/app/main.c
2. THE User/freertos_demo.c SHALL 迁移至src/app/tasks/目录
3. THE Drivers/BSP/目录下所有文件 SHALL 迁移至src/bsp/目录
4. THE Drivers/SYSTEM/目录下所有文件 SHALL 迁移至src/system/目录
5. THE User/stm32f4xx_it.c SHALL 迁移至src/system/stm32f4xx_it.c
6. THE Drivers/STM32F4xx_HAL_Driver/ SHALL 迁移至lib/HAL_Driver/
7. THE Drivers/CMSIS/ SHALL 迁移至lib/CMSIS/
8. THE Middlewares/FreeRTOS/ SHALL 迁移至lib/FreeRTOS/
9. THE Middlewares/lwip/ SHALL 迁移至lib/LwIP/

### Requirement 5: 链接脚本和启动文件

**User Story:** As a 嵌入式开发者, I want 正确配置的链接脚本和启动文件, so that 固件能正确加载到MCU内存中。

#### Acceptance Criteria

1. THE script/stm32f407.ld SHALL 定义STM32F407的Flash和RAM内存区域
2. THE 启动文件startup_stm32f407xx.s SHALL 位于src/system/目录
3. THE 链接脚本 SHALL 定义正确的堆栈大小和中断向量表位置

### Requirement 6: OpenOCD调试配置

**User Story:** As a 嵌入式开发者, I want OpenOCD配置支持DAP-Link下载和调试, so that 可以方便地烧录和调试固件。

#### Acceptance Criteria

1. THE script/openocd.cfg SHALL 配置DAP-Link接口和STM32F4目标芯片
2. WHEN 执行OpenOCD下载命令 THEN 固件 SHALL 正确烧录到目标板Flash
3. THE OpenOCD配置 SHALL 支持GDB远程调试连接

### Requirement 7: 头文件路径重构

**User Story:** As a 嵌入式开发者, I want 统一的头文件包含路径, so that 代码中的#include语句简洁且一致。

#### Acceptance Criteria

1. THE 源文件中的相对路径包含 SHALL 更新为新的目录结构
2. THE CMakeLists.txt SHALL 定义所有必要的头文件搜索路径
3. WHEN 编译项目 THEN 编译器 SHALL 正确找到所有头文件

### Requirement 8: 需要删除的文件

**User Story:** As a 嵌入式开发者, I want 清理Keil相关的冗余文件, so that 项目结构更加简洁。

#### Acceptance Criteria

1. THE Projects/MDK-ARM/目录 SHALL 被删除（Keil工程文件）
2. THE Output/目录 SHALL 被删除（Keil输出文件）
3. THE keilkill.bat SHALL 被删除
4. THE Middlewares/USMART/目录 SHALL 根据需要决定是否保留
5. THE Middlewares/MALLOC/目录 SHALL 根据需要决定是否迁移至src/app/或lib/
