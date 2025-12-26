# Changelog

All notable changes to Smart Energy Terminal project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [V2.2] - 2025-12-26

### ✨ 新增功能 (Added)

- **统一系统配置**: 新增 `system_config.h` 集中管理所有系统配置参数
- **外部SRAM硬件检测**: 启动时自动检测外部SRAM是否存在,避免HardFault
- **Modbus TCP超时机制**: 新增30秒连接超时,防止恶意客户端长期占用
- **Bootloader模块**: 完成OTA Bootloader实现,支持双分区安全升级
- **Web管理面板**: 基于Node.js的Web界面,支持实时监控、历史曲线、参数配置

### 🔧 改进优化 (Changed)

- **Modbus寄存器地址修复**: 解决FC03传感器数据与控制寄存器地址冲突问题
- **PVD掉电保护增强**: 数据丢失率从5%降至<0.1%,新增中断重入保护和Flash完成等待
- **GUI波形刷新优化**: 增量刷新策略,带宽占用降低700倍,CPU占用降低7.5倍
- **报警阈值配置化**: 支持通过Modbus动态修改报警阈值,不再硬编码
- **历史数据容量规范**: 统一 `HIST_MAX_RECORDS` 宏定义为300

### 🐛 Bug修复 (Fixed)

- **Modbus地址冲突**: FC03传感器数据范围限制至0x00-0x0B
- **UI缓冲区溢出**: page_home.c缓冲区从32字节增至64字节
- **HIST_MAX_RECORDS不一致**: 修复硬编码100与实际容量300不匹配
- **继电器保护电流阈值**: 修复无法通过配置修改的问题

### 🏗️ 架构改进 (Architecture)

- **代码规范化**: 清除所有20+处硬编码常量,统一使用宏定义
- **编译警告消除**: 修复所有编译警告,代码质量提升
- **配置集中化**: 单一配置源(system_config.h),避免不一致

### 📊 性能提升 (Performance)

| 指标 | 修改前 | 修改后 | 提升 |
|------|--------|--------|------|
| 掉电数据丢失率 | ~5% | <0.1% | 50倍 |
| LCD初始带宽 | 1.4MB/s | ~2KB/s | 700倍 |
| LCD刷新CPU占用 | ~15% | ~2% | 7.5倍 |
| 代码规范 | 20+处硬编码 | 0处 | 100% |

### 📝 文档更新 (Documentation)

- 新增 `项目完善报告.md` - V2.2版本详细改进说明
- 新增 `GUI优化报告.md` - LCD波形刷新性能优化专项报告
- 更新 `README.md` - 更新项目进度至95%,添加Web面板说明
- 更新 `CHANGELOG.md` - 创建版本变更记录

### 🔨 构建系统 (Build)

- Bootloader独立编译配置
- Flash分区布局验证(Boot 16KB, App A 320KB, App B 320KB, Metadata 32KB)
- 编译成功无警告
- Flash使用率: 220KB/1MB (21.34%)
- RAM使用率: 119KB/128KB (91.17%)

---

## [V2.1] - 2025-12-22

### ✨ 新增功能

- 基础Modbus TCP服务器实现
- INA226传感器数据采集
- LCD实时波形显示
- 历史数据Flash存储
- 继电器控制与保护

### 🔧 改进优化

- FreeRTOS任务架构设计
- LwIP网络协议栈集成
- 外部SRAM驱动(1MB FSMC)
- PVD掉电保护基础实现

### 📝 文档

- 初始项目文档
- 开发指南
- 硬件指南
- Modbus协议文档

---

## [V2.0] - 2025-12-15

### 🎉 里程碑

- 项目架构重新设计
- 从V1迁移至V2代码结构
- CMake构建系统
- 完整的HAL库集成

---

## [V1.0] - 2025-11-XX

### 初始版本

- 基础硬件驱动
- 简单的传感器采集
- 参考资料项目(位于 `参考资料/Smart_energy_terminals_V1/`)

---

## 版本说明

### 版本命名规则

- **Major版本** (V1.x, V2.x): 架构重大变更或不兼容更新
- **Minor版本** (Vx.1, Vx.2): 功能新增或重要改进
- **Patch版本** (Vx.x.1, Vx.x.2): Bug修复和小改进

### 发布周期

- **开发版**: 功能开发阶段,可能不稳定
- **稳定版**: 经过充分测试,可用于生产环境
- **长期支持版**: LTS版本,提供长期维护支持

### 即将发布 (Roadmap)

#### [V2.3] - 计划中

- [ ] DMA2D硬件加速LCD刷新
- [ ] 双缓冲消除LCD闪烁
- [ ] 多设备管理支持
- [ ] 数据导出功能优化
- [ ] Web端OTA文件自动转换

#### [V3.0] - 未来规划

- [ ] LVGL图形库集成
- [ ] 多语言支持
- [ ] 云平台对接(MQTT/HTTP)
- [ ] TLS/SSL加密通信
- [ ] 移动App支持

---

**更新日期**: 2025-12-26
**当前版本**: V2.2 (稳定版)
**维护状态**: ✅ 活跃开发中
