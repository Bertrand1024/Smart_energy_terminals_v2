@echo off
REM ========================================
REM 构建验证脚本
REM ========================================

echo.
echo ========================================
echo 验证CMake构建结果
echo ========================================
echo.

REM 检查构建目录
if not exist "build" (
    echo [错误] build目录不存在
    echo 请先运行: cmake -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
    exit /b 1
)

REM 检查生成的文件
echo [1/4] 检查ELF文件...
if exist "build\SmartEnergy_Monitor.elf" (
    echo [OK] SmartEnergy_Monitor.elf 存在
) else (
    echo [错误] SmartEnergy_Monitor.elf 不存在
    exit /b 1
)

echo [2/4] 检查HEX文件...
if exist "build\SmartEnergy_Monitor.elf.hex" (
    echo [OK] SmartEnergy_Monitor.elf.hex 存在
) else (
    echo [错误] SmartEnergy_Monitor.elf.hex 不存在
    exit /b 1
)

echo [3/4] 检查BIN文件...
if exist "build\SmartEnergy_Monitor.elf.bin" (
    echo [OK] SmartEnergy_Monitor.elf.bin 存在
) else (
    echo [错误] SmartEnergy_Monitor.elf.bin 不存在
    exit /b 1
)

echo [4/4] 检查MAP文件...
if exist "build\SmartEnergy_Monitor.map" (
    echo [OK] SmartEnergy_Monitor.map 存在
) else (
    echo [错误] SmartEnergy_Monitor.map 不存在
    exit /b 1
)

echo.
echo ========================================
echo 文件大小信息
echo ========================================
dir build\SmartEnergy_Monitor.elf* /s | findstr "SmartEnergy"

echo.
echo ========================================
echo 验证完成!
echo ========================================
echo.
echo 下一步:
echo 1. 烧录固件: openocd -f script/openocd.cfg -c "program build/SmartEnergy_Monitor.elf verify reset exit"
echo 2. 调试程序: 在VS Code中按F5启动调试
echo.

exit /b 0
