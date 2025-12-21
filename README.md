# Smart Energy Monitor - STM32F407 项目

基于 STM32F407VET6 的智能能源监控终端项目，使用 CMake + GCC + FreeRTOS + LwIP 构建。

## 项目结构

```
SmartEnergy_Monitor/
├── .vscode/                 # VS Code 配置
│   ├── c_cpp_properties.json
│   ├── launch.json
│   ├── tasks.json
│   └── settings.json
├── cmake/                   # CMake 辅助脚本
│   ├── arm-none-eabi.cmake  # 工具链定义
│   └── utils.cmake          # 辅助宏
├── src/                     # 源代码
│   ├── app/                 # 应用层
│   ├── bsp/                 # 板级支持包
│   └── system/              # 系统层
├── lib/                     # 第三方库
│   ├── HAL_Driver/
│   ├── CMSIS/
│   ├── FreeRTOS/
│   ├── LwIP/
│   └── MALLOC/
├── script/                  # 脚本文件
│   ├── stm32f407.ld         # 链接脚本
│   └── openocd.cfg          # OpenOCD 配置
├── build/                   # 构建输出（自动生成）
└── CMakeLists.txt           # 主构建脚本
```

## 工具链要求

### 必需工具

1. **arm-none-eabi-gcc** - ARM GCC 交叉编译器
   - 推荐版本：10.3 或更高
   - 下载：https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm

2. **CMake** - 构建系统生成器
   - 最低版本：3.20
   - 下载：https://cmake.org/download/

3. **Ninja** - 快速构建工具
   - 下载：https://github.com/ninja-build/ninja/releases
   - 或使用：`pip install ninja`

4. **OpenOCD** - 调试和下载工具
   - 下载：https://github.com/xpack-dev-tools/openocd-xpack/releases

### 可选工具

5. **VS Code** - 推荐的 IDE
   - 扩展：C/C++, CMake Tools, Cortex-Debug

## 项目状态

✅ **CMake构建系统配置完成**  
✅ **首次构建成功** (2025-12-21)

- 所有源文件编译通过 (208个文件)
- 链接成功,生成可执行文件
- 内存使用: FLASH 37.29%, RAM 99.33%, CCMRAM 99.61%

详细构建报告请查看: [构建成功报告](docs/构建成功报告.md)

---

## 快速开始

### 1. 配置工具链

确保所有工具已添加到系统 PATH，或在 `cmake/arm-none-eabi.cmake` 中指定完整路径。

验证工具链：
```bash
arm-none-eabi-gcc --version
cmake --version
ninja --version
openocd --version
```

### 2. 配置项目

```bash
# 创建构建目录
mkdir build
cd build

# 配置 CMake（Debug 模式）
cmake -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake ..

# 或 Release 模式
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake ..
```

### 3. 编译项目

```bash
# 在 build 目录中
ninja

# 或使用 CMake
cmake --build .
```

编译成功后会生成：
- `SmartEnergy_Monitor.elf` - ELF 可执行文件
- `SmartEnergy_Monitor.hex` - HEX 固件文件
- `SmartEnergy_Monitor.bin` - BIN 固件文件
- `SmartEnergy_Monitor.map` - 内存映射文件

### 4. 下载固件

使用 OpenOCD：
```bash
openocd -f script/openocd.cfg -c "program build/SmartEnergy_Monitor.elf verify reset exit"
```

或使用 HEX 文件：
```bash
openocd -f script/openocd.cfg -c "program build/SmartEnergy_Monitor.hex verify reset exit"
```

## VS Code 使用

### 构建任务

按 `Ctrl+Shift+B` 选择构建任务：
- **CMake: Configure** - 配置项目
- **Ninja: Build** - 编译项目（默认）
- **Build: Full** - 完整构建（配置+编译）
- **Clean: Build Directory** - 清理构建
- **Flash: OpenOCD** - 编译并下载

### 调试

1. 按 `F5` 或选择 "Run and Debug"
2. 选择 "OpenOCD Debug (DAP-Link)"
3. 程序会自动编译、下载并开始调试

## 硬件配置

- **MCU**: STM32F407VET6
- **Flash**: 512KB
- **RAM**: 128KB
- **CCM RAM**: 64KB
- **调试器**: CMSIS-DAP (DAP-Link)
- **调试接口**: SWD

## 功能特性

- ✅ FreeRTOS 实时操作系统
- ✅ LwIP 网络协议栈
- ✅ 以太网支持 (LAN8720A)
- ✅ LCD 显示
- ✅ 动态内存管理
- ✅ 多任务调度

## 常见问题

### 1. 找不到工具链

**问题**: `arm-none-eabi-gcc: command not found`

**解决方案**:
- 确保工具链已安装并添加到 PATH
- 或在 `cmake/arm-none-eabi.cmake` 中设置 `TOOLCHAIN_PATH`

### 2. OpenOCD 连接失败

**问题**: `Error: unable to open CMSIS-DAP device`

**解决方案**:
- 检查 DAP-Link 驱动是否正确安装
- 确认调试器已连接到目标板
- 尝试降低 SWD 频率（修改 `script/openocd.cfg` 中的 `adapter speed`）

### 3. 链接错误

**问题**: `region 'FLASH' overflowed`

**解决方案**:
- 检查 `script/stm32f407.ld` 中的内存配置
- 优化代码大小（使用 `-Os` 编译选项）
- 移除未使用的库和功能

### 4. 头文件找不到

**问题**: `fatal error: xxx.h: No such file or directory`

**解决方案**:
- 检查 `CMakeLists.txt` 中的 `include_directories`
- 确保所有库文件已正确迁移到 `lib/` 目录

## 清理旧文件

项目已从 Keil MDK 迁移到 CMake。如果确认新构建系统工作正常，可以运行清理脚本：

```bash
cleanup_old_files.bat
```

**警告**: 此操作不可逆！请确保：
1. 新项目已成功构建
2. 所有功能已验证
3. 已备份重要数据

## 项目维护

### 添加新源文件

CMake 会自动扫描以下目录中的源文件：
- `src/app/`
- `src/bsp/`
- `src/system/`

添加新文件后，重新运行 CMake 配置即可。

### 修改编译选项

编辑 `cmake/arm-none-eabi.cmake` 修改编译器标志。

### 修改链接脚本

编辑 `script/stm32f407.ld` 修改内存布局和堆栈大小。

## 许可证

本项目基于原 Keil 项目迁移，保留原有许可证。

## 联系方式

- 原作者：正点原子团队 (ALIENTEK)
- 项目迁移：CMake + GCC 工具链

---

**注意**: 本 README 由项目重构工具自动生成。


## 相关文档

- [项目状态报告](docs/项目状态.md) - 详细的迁移状态和验证结果
- [构建成功报告](docs/构建成功报告.md) - 首次构建的详细信息
- [迁移总结](docs/迁移总结.md) - 完整的迁移过程和技术决策

---

**项目状态**: ✅ 构建系统迁移完成  
**最后更新**: 2025-12-21
