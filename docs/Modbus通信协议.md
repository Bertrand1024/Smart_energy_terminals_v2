<!--
 * @Author: 胡明豪 huminghao@henu.edu.cn
 * @Date: 2025-12-23 11:16:52
 * @LastEditors: 胡明豪 huminghao@henu.edu.cn
 * @LastEditTime: 2025-12-23 11:30:20
 * @FilePath: \Smart_energy_terminals_v2\docs\Modbus通信协议.md
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
-->
# Modbus TCP 通信协议文档

## 1. 协议概述

本设备作为 Modbus TCP Server 运行，支持通过标准 Modbus TCP 协议进行数据采集与控制。

- **物理层**: Ethernet (RJ45)
- **传输层**: TCP/IP
- **端口号**: 502
- **设备 ID (Unit ID)**: 1 (默认)
- **数据格式**: Big-Endian (大端模式), 浮点数采用 IEEE-754 标准 ABCD 排列

## 2. 功能码支持

| 功能码 | 描述 | 用途 |
| :--- | :--- | :--- |
| **0x04** | Read Input Registers | 读取实时传感器数据 (电压、电流、功率、电能等) - **推荐** |
| **0x03** | Read Holding Registers | 读取控制参数(继电器/保护) 及 传感器数据(兼容模式) |
| **0x06** | Write Single Register | 写单个控制参数 (继电器控制) |
| **0x10** | Write Multiple Registers | 写多个控制参数 |

## 3. 寄存器地址映射

### 3.1 传感器数据 (Read Only)
支持功能码: **0x04 (Input Regs)**, **0x03 (Holding Regs)**

数据类型说明：
- **Float**: 32位浮点数，占用 2 个寄存器。
- **UINT32**: 32位无符号整数，占用 2 个寄存器。

| 寄存器地址 | PLC地址(3x/4x) | 数据名称 | 数据类型 | 单位 | 描述 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **0x0000** | 30001 / 40001 | 电压 (Voltage) | Float | V | 实时电压值 |
| **0x0002** | 30003 / 40003 | 电流 (Current) | Float | A | 实时电流值 |
| **0x0004** | 30005 / 40005 | 功率 (Power) | Float | W | 实时有功功率 |
| **0x0006** | 30007 / 40007 | 电能 (Energy) | Float | Wh | 累计消耗电能 |
| **0x0008** | 30009 / 40009 | 分辨率 (Reserved) | Float | - | 预留 |
| **0x000A** | 30011 / 40011 | 时间戳 (Timestamp) | UINT32 | ms | 系统运行时间 |

### 3.2 控制参数 (Read/Write)
支持功能码: **0x03 (Read)**, **0x06 (Write)**

| 寄存器地址 | PLC地址 | 参数名称 | 数据类型 | 单位 | 读/写 | 描述 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **0x0064** | 40101 | 继电器控制 | UINT16 | - | R/W | 0: 断开 (OFF), 1: 闭合 (ON) |
| **0x0065** | 40102 | 电流保护阈值 | Float | A | R/W | 超过该电流值自动断开继电器 |
| **0x0067** | 40104 | 自动重合闸 | UINT16 | - | R/W | 0: 禁用, 1: 启用 (保护后自动尝试闭合) |

## 4. 示例报文

### 4.1 读取实时数据 (读取电压、电流)
**请求:** `00 01 00 00 00 06 01 04 00 00 00 04` (或者功能码 03)
- Transaction ID: `00 01`
- Protocol ID: `00 00`
- Length: `00 06`
- Unit ID: `01`
- Function Code: `04` (或 `03`)
- Start Address: `00 00`
- Quantity: `00 04` (读取4个寄存器，即电压和电流)

### 4.2 控制继电器闭合
**请求:** `00 02 00 00 00 06 01 06 00 64 00 01`
- Function Code: `06`
- Register Address: `00 64` (40101)
- Value: `00 01` (ON)
