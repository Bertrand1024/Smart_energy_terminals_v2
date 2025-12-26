cmake_minimum_required(VERSION 3.20)

# 包含工具链文件必须在 project() 之前
# 使用方法: cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake ..

# 项目名称和语言
project(SmartEnergy_Monitor C CXX ASM)

# C/C++ 标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 包含辅助工具
include(cmake/utils.cmake)

# ==============================================================================
# 编译定义
# ==============================================================================
add_compile_definitions(
    STM32F407xx
    USE_HAL_DRIVER
    ARM_MATH_CM4
    SYS_SUPPORT_OS=1
)

# ==============================================================================
# 头文件包含路径
# ==============================================================================
include_directories(
    # 系统层
    ${CMAKE_SOURCE_DIR}/src/system
    ${CMAKE_SOURCE_DIR}/src/system/delay
    ${CMAKE_SOURCE_DIR}/src/system/sys
    ${CMAKE_SOURCE_DIR}/src/system/usart
    
    # BSP层
    ${CMAKE_SOURCE_DIR}/src/bsp
    ${CMAKE_SOURCE_DIR}/src/bsp/lcd
    ${CMAKE_SOURCE_DIR}/src/bsp/led
    ${CMAKE_SOURCE_DIR}/src/bsp/key
    ${CMAKE_SOURCE_DIR}/src/bsp/spi
    ${CMAKE_SOURCE_DIR}/src/bsp/w25q128
    ${CMAKE_SOURCE_DIR}/src/bsp/sram
    ${CMAKE_SOURCE_DIR}/src/app/storage
    ${CMAKE_SOURCE_DIR}/src/app/ota
    ${CMAKE_SOURCE_DIR}/src/boot
    ${CMAKE_SOURCE_DIR}/src/bsp/pvd
    ${CMAKE_SOURCE_DIR}/src/bsp/timer
    ${CMAKE_SOURCE_DIR}/src/bsp/ethernet
    ${CMAKE_SOURCE_DIR}/src/bsp/i2c
    ${CMAKE_SOURCE_DIR}/src/bsp/ina226
    ${CMAKE_SOURCE_DIR}/src/bsp/relay
    ${CMAKE_SOURCE_DIR}/src/bsp/touch
    
    # 应用层
    ${CMAKE_SOURCE_DIR}/src/app
    ${CMAKE_SOURCE_DIR}/src/app/inc
    ${CMAKE_SOURCE_DIR}/src/app/tasks
    
    # HAL库
    ${CMAKE_SOURCE_DIR}/lib/HAL_Driver/Inc
    ${CMAKE_SOURCE_DIR}/lib/HAL_Driver/Inc/Legacy
    
    # CMSIS
    ${CMAKE_SOURCE_DIR}/lib/CMSIS/Include
    ${CMAKE_SOURCE_DIR}/lib/CMSIS/Device/ST/STM32F4xx/Include
    
    # FreeRTOS
    ${CMAKE_SOURCE_DIR}/lib/FreeRTOS/include
    ${CMAKE_SOURCE_DIR}/lib/FreeRTOS/portable/GCC/ARM_CM4F
    
    # LwIP
    ${CMAKE_SOURCE_DIR}/lib/LwIP
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/include
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/include/lwip
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/include/netif
    ${CMAKE_SOURCE_DIR}/lib/LwIP/system
    ${CMAKE_SOURCE_DIR}/lib/LwIP/arch
    
    # MALLOC
    ${CMAKE_SOURCE_DIR}/lib/MALLOC
)

# ==============================================================================
# 源文件收集
# ==============================================================================

# 应用层源文件
file(GLOB_RECURSE APP_SOURCES
    ${CMAKE_SOURCE_DIR}/src/app/*.c
)

# BSP层源文件
file(GLOB_RECURSE BSP_SOURCES
    ${CMAKE_SOURCE_DIR}/src/bsp/*/*.c
)

# 系统层源文件
file(GLOB_RECURSE SYSTEM_SOURCES
    ${CMAKE_SOURCE_DIR}/src/system/*.c
    ${CMAKE_SOURCE_DIR}/src/system/*/*.c
)

# 添加 syscalls.c
list(APPEND SYSTEM_SOURCES ${CMAKE_SOURCE_DIR}/src/system/syscalls.c)

# 启动文件
set(STARTUP_FILE
    ${CMAKE_SOURCE_DIR}/src/system/startup_stm32f407xx.s
)

# HAL库源文件 (排除模板文件)
file(GLOB HAL_SOURCES
    ${CMAKE_SOURCE_DIR}/lib/HAL_Driver/Src/*.c
)
# 排除HAL库的模板文件,避免重复定义
list(FILTER HAL_SOURCES EXCLUDE REGEX ".*_template\\.c$")

# FreeRTOS源文件
file(GLOB FREERTOS_SOURCES
    ${CMAKE_SOURCE_DIR}/lib/FreeRTOS/*.c
    ${CMAKE_SOURCE_DIR}/lib/FreeRTOS/portable/GCC/ARM_CM4F/*.c
    ${CMAKE_SOURCE_DIR}/lib/FreeRTOS/portable/MemMang/heap_4.c
)

# LwIP源文件
file(GLOB_RECURSE LWIP_SOURCES
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/api/*.c
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/core/*.c
    ${CMAKE_SOURCE_DIR}/lib/LwIP/src/netif/*.c
    ${CMAKE_SOURCE_DIR}/lib/LwIP/arch/*.c
)

# MALLOC源文件
file(GLOB MALLOC_SOURCES
    ${CMAKE_SOURCE_DIR}/lib/MALLOC/*.c
)

# ==============================================================================
# 创建可执行文件
# ==============================================================================
add_executable(${PROJECT_NAME}.elf
    ${APP_SOURCES}
    ${BSP_SOURCES}
    ${SYSTEM_SOURCES}
    ${STARTUP_FILE}
    ${HAL_SOURCES}
    ${FREERTOS_SOURCES}
    ${LWIP_SOURCES}
    ${MALLOC_SOURCES}
)

# ==============================================================================
# 编译选项 - 抑制不影响功能的警告
# ==============================================================================
target_compile_options(${PROJECT_NAME}.elf PRIVATE
    -Wno-format              # 忽略 LwIP 格式化字符串警告
    -Wno-missing-braces      # 忽略初始化器缺少大括号警告
)

# ==============================================================================
# 链接脚本
# ==============================================================================
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/script/stm32f407.ld)
target_link_options(${PROJECT_NAME}.elf PRIVATE
    -T${LINKER_SCRIPT}
    -Wl,-Map=${PROJECT_NAME}.map,--cref
    -Wl,--print-memory-usage
    -u _printf_float  # 启用浮点数printf支持
)

# ==============================================================================
# 生成 HEX 和 BIN 文件
# ==============================================================================
generate_binary_files(${PROJECT_NAME}.elf)

# ==============================================================================
# 打印构建信息
# ==============================================================================
message(STATUS "")
message(STATUS "========================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "C Flags: ${CMAKE_C_FLAGS}")
message(STATUS "Linker Script: ${LINKER_SCRIPT}")
message(STATUS "========================================")
message(STATUS "")
