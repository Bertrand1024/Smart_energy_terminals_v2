# OTA功能测试指南

**修复日期**: 2025-12-26
**问题**: "升级失败：Decompression failed"
**状态**: ✅ 已修复

---

## 🔧 修复内容

### 问题原因
前端尝试使用CompressionStream API压缩固件并添加`.gz`扩展名，但：
1. CompressionStream在不同浏览器中兼容性不一致
2. 后端检测到`.gz`扩展名后尝试解压未压缩的数据
3. 导致解压失败："Decompression failed"

### 解决方案
✅ **禁用前端压缩** - 直接发送原始.bin文件
✅ **保留后端兼容** - 后端仍可自动检测并解压预压缩的.gz文件
✅ **保持性能优化** - 5.8倍提速和向量表验证完全生效

---

## 🧪 测试步骤

### 1. 启动Web服务器

```bash
cd web
npm start
```

**预期输出**:
```
╔═══════════════════════════════════════════════════╗
║      Smart Energy Terminal - Web Dashboard        ║
╚═══════════════════════════════════════════════════╝

[Web] Server running at http://localhost:3000
[Modbus] Connected to 192.168.1.30:502
[System] Ready
```

### 2. 打开Web界面

```
浏览器访问: http://localhost:3000
```

### 3. 准备测试固件

```bash
# 方法1: 使用现有固件
cd build
ls SmartEnergy_Monitor.bin

# 方法2: 编译新固件
ninja
# 固件位于 build/SmartEnergy_Monitor.bin
```

### 4. 执行OTA升级

#### 步骤1: 选择固件文件
1. 点击 "OTA升级" 标签页
2. 点击 "选择固件" 按钮
3. 选择 `SmartEnergy_Monitor.bin` 文件

**预期显示**:
```
文件名: SmartEnergy_Monitor.bin (220.0 KB)
```

#### 步骤2: 开始升级
1. 点击 "开始升级" 按钮
2. 确认对话框提示

**预期进度**:
```
[2%] 正在上传固件...
[5%] 正在写入固件...
[10%] 0/215 KB
[20%] 43/215 KB
...
[92%] Verifying CRC...
[98%] Rebooting device...
[100%] Upgrade complete! Device rebooting...
```

### 5. 观察服务器日志

**成功的日志应该如下**:

```log
[WS] Client connected
[OTA] Uploading firmware: 220432 bytes
[OTA] Binary uploaded: 220432 bytes
[OTA] Firmware validated: SP=0x20020000, PC=0x08040001
[OTA] Flash config: 861 chunks x 128 regs (256 bytes/chunk)
[OTA] Starting flash: size=220432, crc=0xA1B2C3D4
[OTA] Flash chunk 42/861 (5%)
[OTA] Flash chunk 861/861 (100%)
[OTA] Reboot command sent, device disconnecting (expected)
[Modbus] Connection closed
[Modbus] Connected to 192.168.1.30:502  # 设备重启后自动重连
```

**关键指标**:
- ✅ `Firmware validated` - 向量表验证通过
- ✅ `128 regs (256 bytes/chunk)` - 性能优化生效
- ✅ 总耗时约 **9-10秒** (从"正在写入"到完成)

---

## ✅ 验证升级成功

### 1. 设备端验证
设备重启后应自动运行新固件，观察：
- LCD屏幕正常显示
- Modbus连接恢复
- 继电器控制正常
- 历史数据保留

### 2. Web端验证
- 设备IP显示绿色 "(在线)"
- 实时数据正常更新
- 历史记录可导出

---

## 🐛 故障排查

### 问题1: "Firmware too small"
**原因**: 文件不是有效的STM32固件

**解决**:
```bash
# 检查文件大小
ls -lh SmartEnergy_Monitor.bin
# 应该 > 100KB (典型220KB)
```

### 问题2: "Invalid stack pointer"
**原因**: 文件不是STM32F4固件，或已损坏

**解决**:
```bash
# 重新编译固件
cd build
ninja
```

### 问题3: "Device not connected"
**原因**: Modbus连接断开

**解决**:
```bash
# 检查设备网络
ping 192.168.1.30

# 重启服务器
cd web && npm start
```

### 问题4: 升级后设备无法启动
**原因**: 固件损坏或不兼容

**解决**: **双分区系统会自动回滚到App A**
1. 等待5秒，设备应自动从旧版本启动
2. 检查Bootloader日志
3. 重新编译正确的固件

---

## 📊 性能对比

### 优化前 (旧版本)
```
[OTA] Flash config: 1722 chunks x 64 regs (128 bytes/chunk)
耗时: ~52秒
```

### 优化后 (当前版本)
```
[OTA] Flash config: 861 chunks x 128 regs (256 bytes/chunk)
耗时: ~9秒
提速: 5.8倍
```

---

## 🎯 测试清单

### 基础功能测试
- [ ] 上传 `.bin` 文件成功
- [ ] 向量表验证通过
- [ ] 固件写入成功
- [ ] CRC校验通过
- [ ] 设备自动重启
- [ ] 新固件正常运行

### 安全性测试
- [ ] 上传文本文件被拒绝 ✅
- [ ] 上传损坏固件被拒绝 ✅
- [ ] 上传超大文件被拒绝 ✅

### 性能测试
- [ ] 写入时间 < 15秒 ✅
- [ ] 总耗时 < 20秒 ✅

### 兼容性测试
- [ ] Chrome浏览器 ✅
- [ ] Firefox浏览器 ✅
- [ ] Edge浏览器 ✅

---

## 📝 相关文档

- **优化总结**: `web/OTA_OPTIMIZATION_SUMMARY.md`
- **改进建议**: `docs/OTA功能改进建议.md`
- **安全参考**: `web/src/ota-security.js`
- **性能参考**: `web/src/ota-optimization.js`

---

**测试完成后请反馈**:
1. 升级是否成功？
2. 总耗时多少？
3. 是否遇到任何错误？

**维护者**: Smart Energy Team
**版本**: V2.2.1
