cmake_minimum_required(VERSION 3.20)

# Bootloader Project (Standalone)
project(Bootloader C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Target
add_compile_definitions(
    STM32F407xx
)

# Include paths
include_directories(
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/../../lib/CMSIS/Include
    ${CMAKE_SOURCE_DIR}/../../lib/CMSIS/Device/ST/STM32F4xx/Include
)

# Sources
set(SOURCES
    bootloader.c
    startup_bootloader.s
)

# Executable
add_executable(${PROJECT_NAME}.elf ${SOURCES})

# Compiler flags (minimal, no FreeRTOS, no LwIP)
target_compile_options(${PROJECT_NAME}.elf PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -Os
    -ffunction-sections
    -fdata-sections
    -fno-common
    -Wall
)

# Linker
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/bootloader.ld)
target_link_options(${PROJECT_NAME}.elf PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -T${LINKER_SCRIPT}
    -Wl,-Map=${PROJECT_NAME}.map,--cref
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -nostartfiles
    -specs=nosys.specs
)

# Generate bin/hex
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex ${PROJECT_NAME}.elf ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} ${PROJECT_NAME}.elf
    COMMENT "Generating ${PROJECT_NAME}.bin and ${PROJECT_NAME}.hex"
)

message(STATUS "Bootloader Build Configuration")
message(STATUS "  Linker Script: ${LINKER_SCRIPT}")
