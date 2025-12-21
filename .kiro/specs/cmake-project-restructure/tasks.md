# Implementation Plan

## 阶段一：准备工作

- [x] 1. 创建新项目目录结构



  - 重命名当前目录为SmartEnergy_Monitor
  - 创建所有子目录：.vscode、cmake、src/app、src/app/tasks、src/app/inc、src/bsp、src/drivers、src/system、lib、script
  - _Requirements: 1.1, 1.2, 1.3, 1.4_

## 阶段二：第三方库迁移

- [x] 2. 迁移HAL库和CMSIS



  - [x] 2.1 迁移HAL_Driver


    - 将 `Drivers/STM32F4xx_HAL_Driver/` 整体复制到 `lib/HAL_Driver/`
    - _Requirements: 4.6_
  - [x] 2.2 迁移CMSIS


    - 将 `Drivers/CMSIS/` 整体复制到 `lib/CMSIS/`
    - _Requirements: 4.7_

- [x] 3. 迁移中间件





  - [x] 3.1 迁移FreeRTOS


    - 将 `Middlewares/FreeRTOS/` 整体复制到 `lib/FreeRTOS/`


    - _Requirements: 4.8_
  - [x] 3.2 迁移LwIP





    - 将 `Middlewares/lwip/` 整体复制到 `lib/LwIP/`
    - _Requirements: 4.9_
  - [x] 3.3 迁移MALLOC


    - 将 `Middlewares/MALLOC/` 复制到 `lib/MALLOC/`
    - _Requirements: 4.9_



## 阶段三：系统层代码迁移

- [x] 4. 迁移系统级代码
  - [x] 4.1 迁移SYSTEM目录
    - 将 `Drivers/SYSTEM/delay/` 复制到 `src/system/delay/`
    - 将 `Drivers/SYSTEM/sys/` 复制到 `src/system/sys/`
    - 将 `Drivers/SYSTEM/usart/` 复制到 `src/system/usart/`
    - _Requirements: 4.4_
  - [x] 4.2 迁移中断和HAL配置文件
    - 将 `User/stm32f4xx_it.c` 复制到 `src/system/stm32f4xx_it.c`
    - 将 `User/stm32f4xx_it.h` 复制到 `src/system/stm32f4xx_it.h`
    - 将 `User/stm32f4xx_hal_conf.h` 复制到 `src/system/stm32f4xx_hal_conf.h`
    - _Requirements: 4.5_
  - [x] 4.3 迁移system_stm32f4xx.c
    - 将 `Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/system_stm32f4xx.c` 复制到 `src/system/system_stm32f4xx.c`
    - _Requirements: 5.2_








## 阶段四：BSP层代码迁移

- [x] 5. 迁移板级支持包
  - [x] 5.1 迁移LCD驱动
    - 将 `Drivers/BSP/LCD/` 复制到 `src/bsp/lcd/`
    - _Requirements: 4.3_
  - [x] 5.2 迁移以太网驱动
    - 将 `Drivers/BSP/ETHERNET/` 复制到 `src/bsp/ethernet/`
    - _Requirements: 4.3_
  - [x] 5.3 迁移其他BSP模块
    - 将 `Drivers/BSP/KEY/` 复制到 `src/bsp/key/`
    - 将 `Drivers/BSP/LED/` 复制到 `src/bsp/led/`
    - 将 `Drivers/BSP/SRAM/` 复制到 `src/bsp/sram/`
    - 将 `Drivers/BSP/TIMER/` 复制到 `src/bsp/timer/`
    - _Requirements: 4.3_





## 阶段五：应用层代码迁移

- [x] 6. 迁移应用层代码
  - [x] 6.1 迁移主程序
    - 将 `User/main.c` 复制到 `src/app/main.c`
    - _Requirements: 4.1_
  - [x] 6.2 迁移FreeRTOS任务
    - 将 `User/freertos_demo.c` 复制到 `src/app/tasks/freertos_demo.c`
    - 将 `User/freertos_demo.h` 复制到 `src/app/inc/freertos_demo.h`
    - 将 `User/FreeRTOSConfig.h` 复制到 `src/app/inc/FreeRTOSConfig.h`
    - _Requirements: 4.2_



## 阶段六：创建构建系统文件

- [x] 7. 创建CMake工具链文件
  - [x] 7.1 创建arm-none-eabi.cmake
    - 在 `cmake/` 目录创建工具链定义文件
    - 配置交叉编译器、CPU标志、编译选项
    - _Requirements: 2.1, 2.2_
  - [x] 7.2 创建utils.cmake
    - 创建辅助宏（如自动搜索源文件）
    - _Requirements: 2.2_

- [x] 8. 创建链接脚本
  - 在 `script/` 目录创建 `stm32f407.ld`
  - 定义FLASH、RAM、CCMRAM、EXTSRAM内存区域
  - 配置堆栈大小和中断向量表
  - _Requirements: 5.1, 5.3_

- [x] 9. 创建GCC格式启动文件
  - 将Keil ARM汇编格式转换为GCC汇编格式
  - 保存到 `src/system/startup_stm32f407xx.s`
  - _Requirements: 5.2_

- [x] 10. 创建主CMakeLists.txt
  - 定义项目名称和最低CMake版本
  - 配置编译定义（STM32F407xx等）
  - 添加所有源文件和头文件路径
  - 配置链接脚本和输出文件生成
  - 排除模板文件和重复定义文件
  - _Requirements: 2.1, 2.3, 2.4, 2.5, 7.2_

## 阶段七：创建VS Code配置

- [x] 11. 创建VS Code配置文件
  - [x] 11.1 创建c_cpp_properties.json
    - 配置Clang语义分析引擎
    - 添加所有头文件包含路径
    - 定义编译器宏
    - _Requirements: 3.1, 3.4_
  - [x] 11.2 创建tasks.json
    - 定义简化的构建任务（Build, Flash, Clean）
    - 使用CMake + Ninja构建
    - _Requirements: 3.2_
  - [x] 11.3 创建launch.json
    - 配置OpenOCD调试器
    - 配置DAP-Link接口
    - 配置GDB连接
    - _Requirements: 3.3_
  - [x] 11.4 创建settings.json
    - 配置文件关联
    - 配置CMake Tools扩展
    - 添加工具链文件参数
    - _Requirements: 3.1_
  - [x] 11.5 创建cmake-kits.json
    - 配置ARM GCC工具链套件
    - 指定工具链文件路径

- [x] 12. 创建OpenOCD配置
  - 在 `script/` 目录创建 `openocd.cfg`
  - 配置CMSIS-DAP接口
  - 配置STM32F4目标
  - _Requirements: 6.1, 6.3_

## 阶段八：更新头文件路径

- [x] 13. 更新源文件中的#include路径
  - [x] 13.1 更新src/app/目录下的文件
    - 更新main.c中的包含路径
    - 更新freertos_demo.c中的包含路径
    - _Requirements: 7.1_
  - [x] 13.2 更新src/system/目录下的文件
    - 更新stm32f4xx_it.c中的包含路径
    - 更新delay.c、sys.c、usart.c中的包含路径
    - _Requirements: 7.1_
  - [x] 13.3 更新src/bsp/目录下的文件
    - 更新所有BSP模块的包含路径（LCD, Ethernet, KEY, LED, SRAM, TIMER）
    - _Requirements: 7.1_
  - [x] 13.4 更新lib/目录下的文件
    - 更新lib/LwIP/arch/目录下的包含路径
    - 更新lib/MALLOC/目录下的包含路径
    - _Requirements: 7.1_

## 阶段九：修复构建错误

- [x] 14. 修复编译和链接错误
  - [x] 14.1 修复工具链配置问题
    - 添加cmake.configureArgs到settings.json
    - 创建cmake-kits.json指定工具链
  - [x] 14.2 修复头文件路径问题
    - 添加LwIP根目录到include路径
  - [x] 14.3 修复malloc.c的Keil特定语法
    - 添加GCC条件编译支持__attribute__((aligned(64)))
  - [x] 14.4 修复链接脚本内存定义
    - 添加EXTSRAM内存区域和.extsram段定义
  - [x] 14.5 修复内存溢出问题
    - 禁用外部SRAM内存池（MEM3_MAX_SIZE = 0）
  - [x] 14.6 修复lwip_localtime未定义
    - 将extern声明改为实际定义
  - [x] 14.7 修复FreeRTOS trace宏未定义
    - 添加空宏定义到FreeRTOSConfig.h
  - [x] 14.8 修复LCD函数重复定义
    - 排除lcd_ex.c（被lcd.c包含）
  - [x] 14.9 修复HAL模板文件重复定义
    - 排除*_template.c文件
  - [x] 14.10 修复定时器冲突
    - 修改gtim使用TIM2（btim使用TIM3）
  - [x] 14.11 修复HAL_TIM_PeriodElapsedCallback重复定义
    - 合并到gtim.c统一处理所有定时器

## 阶段十：验证构建和创建文档

- [x] 15. 验证构建系统
  - 执行CMake配置命令
  - 执行Ninja构建
  - 验证生成.hex和.bin文件
  - 构建成功：208个文件编译，生成所有输出文件
  - _Requirements: 2.3, 2.4, 2.5, 7.3_

- [x] 16. 创建项目文档
  - [x] 16.1 创建README.md
    - 项目概述、快速开始、构建说明
  - [x] 16.2 创建快速开始.md
    - 5分钟快速上手指南
  - [x] 16.3 创建docs/构建成功报告.md
    - 详细构建结果和内存使用情况
  - [x] 16.4 创建docs/迁移总结.md
    - 完整迁移过程和技术决策
  - [x] 16.5 创建docs/项目状态.md
    - 项目当前状态和验证清单
  - [x] 16.6 创建docs/验证清单.md
    - 全面的验证检查列表
  - [x] 16.7 创建script/verify_build.bat
    - 自动化构建验证脚本

## 阶段十一：清理旧文件（待执行）

- [ ] 17. 删除Keil相关文件
  - 删除 `Projects/MDK-ARM/` 目录
  - 删除 `Output/` 目录
  - 删除 `keilkill.bat`
  - 删除 `Middlewares/USMART/` 目录（已移除引用）
  - 删除原 `Drivers/`、`Middlewares/`、`User/` 目录（确认迁移完成后）
  - _Requirements: 8.1, 8.2, 8.3, 8.4_
  - **注意：用户可使用cleanup_old_files.bat交互式清理**

---

## 项目完成状态

### ✅ 已完成的工作

**阶段一至五：文件迁移** - 所有源文件已成功从Keil项目结构迁移到新的CMake项目结构
- HAL_Driver、CMSIS、FreeRTOS、LwIP、MALLOC库已迁移
- 系统层代码（delay、sys、usart、中断处理）已迁移
- BSP层代码（LCD、Ethernet、KEY、LED、SRAM、TIMER）已迁移
- 应用层代码（main.c、FreeRTOS任务）已迁移

**阶段六：构建系统** - 完整的CMake构建系统已创建并正常工作
- arm-none-eabi.cmake工具链文件
- utils.cmake辅助宏
- stm32f407.ld链接脚本（包含EXTSRAM支持）
- startup_stm32f407xx.s GCC启动文件
- CMakeLists.txt主构建脚本

**阶段七：VS Code配置** - 完整的开发环境配置
- c_cpp_properties.json（IntelliSense配置）
- tasks.json（简化的构建任务）
- launch.json（OpenOCD调试配置）
- settings.json（CMake Tools配置）
- cmake-kits.json（工具链套件）
- openocd.cfg（OpenOCD配置）

**阶段八：头文件路径更新** - 所有30个源文件的#include路径已更新为新结构

**阶段九：构建错误修复** - 所有11个构建问题已解决
1. CMake Tools工具链配置
2. LwIP头文件路径
3. malloc.c的GCC兼容性
4. 链接脚本EXTSRAM定义
5. 内存溢出（禁用外部SRAM）
6. lwip_localtime定义
7. FreeRTOS trace宏
8. LCD函数重复定义
9. HAL模板文件排除
10. 定时器冲突解决
11. HAL_TIM_PeriodElapsedCallback合并

**阶段十：验证和文档** - 首次构建成功，完整文档已创建
- ✅ 构建成功：208个文件编译通过
- ✅ 生成文件：.elf (2.2MB)、.hex (550KB)、.bin (195KB)
- ✅ 内存使用：FLASH 37.29%、RAM 99.33%、CCMRAM 99.61%
- ✅ 文档：README.md、快速开始.md、构建成功报告.md、迁移总结.md、项目状态.md、验证清单.md

### 📋 待执行的工作

**阶段十一：清理旧文件** - 可选，用户决定何时执行
- 使用提供的cleanup_old_files.bat脚本交互式清理旧Keil文件
- 或手动删除Projects/、Output/、Drivers/、Middlewares/、User/等旧目录

### 🎯 下一步建议

1. **硬件测试**：将固件烧录到STM32F407VET6开发板进行功能验证
2. **功能验证**：测试LED、LCD、以太网、按键等外设功能
3. **性能优化**：根据需要调整编译优化级别（当前为-Og）
4. **内存优化**：RAM和CCMRAM使用率较高，可考虑优化内存分配
5. **清理旧文件**：确认功能正常后，使用cleanup_old_files.bat清理旧Keil文件

---

## 手动执行指南

### 步骤1：创建目录结构

```bash
# 在项目根目录执行
mkdir -p .vscode cmake src/app/tasks src/app/inc src/bsp src/drivers/include src/system lib script
```

### 步骤2：迁移文件（使用复制命令）

```bash
# Windows CMD 示例
xcopy /E /I Drivers\STM32F4xx_HAL_Driver lib\HAL_Driver
xcopy /E /I Drivers\CMSIS lib\CMSIS
xcopy /E /I Middlewares\FreeRTOS lib\FreeRTOS
xcopy /E /I Middlewares\lwip lib\LwIP
xcopy /E /I Middlewares\MALLOC lib\MALLOC

xcopy /E /I Drivers\SYSTEM\delay src\system\delay
xcopy /E /I Drivers\SYSTEM\sys src\system\sys
xcopy /E /I Drivers\SYSTEM\usart src\system\usart

xcopy /E /I Drivers\BSP\LCD src\bsp\lcd
xcopy /E /I Drivers\BSP\ETHERNET src\bsp\ethernet
xcopy /E /I Drivers\BSP\KEY src\bsp\key
xcopy /E /I Drivers\BSP\LED src\bsp\led
xcopy /E /I Drivers\BSP\SRAM src\bsp\sram
xcopy /E /I Drivers\BSP\TIMER src\bsp\timer

copy User\main.c src\app\main.c
copy User\freertos_demo.c src\app\tasks\freertos_demo.c
copy User\freertos_demo.h src\app\inc\freertos_demo.h
copy User\FreeRTOSConfig.h src\app\inc\FreeRTOSConfig.h
copy User\stm32f4xx_it.c src\system\stm32f4xx_it.c
copy User\stm32f4xx_it.h src\system\stm32f4xx_it.h
copy User\stm32f4xx_hal_conf.h src\system\stm32f4xx_hal_conf.h
copy Drivers\CMSIS\Device\ST\STM32F4xx\Source\Templates\system_stm32f4xx.c src\system\system_stm32f4xx.c
```

### 步骤3：构建验证

```bash
# 创建构建目录并配置
mkdir build
cd build
cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake ..

# 构建
ninja

# 下载固件
openocd -f ../script/openocd.cfg -c "program SmartEnergy_Monitor.hex verify reset exit"
```
