# Smart Energy Terminal - API 参考文档

本文档详细说明了 Smart Energy Terminal 的 Modbus TCP API 和 Web API 接口。

---

## 📋 目录

- [Modbus TCP API](#modbus-tcp-api)
- [Web REST API](#web-rest-api)
- [WebSocket API](#websocket-api)
- [错误代码](#错误代码)
- [示例代码](#示例代码)

---

## 🔌 Modbus TCP API

设备作为 Modbus TCP Server 运行在 `192.168.1.100:502`

### 连接参数

| 参数 | 值 |
|:-----|:---|
| 协议 | Modbus TCP |
| IP地址 | 192.168.1.100 (默认) |
| 端口 | 502 |
| Unit ID | 1 |
| 超时时间 | 30秒 |
| 字节序 | Big-Endian (ABCD) |
| 浮点数格式 | IEEE-754 Big-Endian |

---

### 寄存器地址映射

#### 输入寄存器 (Input Registers, 只读)

**功能码**: `0x04`

| 地址 | 寄存器数量 | 数据类型 | 名称 | 单位 | 描述 |
|:----:|:---------:|:--------|:-----|:----|:----|
| **0x0000** | 2 | Float32 | Voltage | V | 实时电压值 |
| **0x0002** | 2 | Float32 | Current | A | 实时电流值 |
| **0x0004** | 2 | Float32 | Power | W | 实时有功功率 |
| **0x0006** | 2 | Float32 | Energy | Wh | 累计消耗电能 |
| **0x0008** | 2 | Float32 | Reserved | - | 预留 |
| **0x000A** | 2 | UINT32 | Timestamp | ms | 系统运行时间 |

#### 保持寄存器 (Holding Registers, 可读写)

**功能码**: `0x03` (读), `0x06` (写单个), `0x10` (写多个)

| 地址 | 寄存器数量 | 数据类型 | 名称 | 默认值 | 读写 | 描述 |
|:----:|:---------:|:--------|:-----|:------:|:----:|:----|
| **0x0064** | 1 | UINT16 | RelayControl | 0 | R/W | 继电器控制 (0=OFF, 1=ON) |
| **0x0065** | 2 | Float32 | ProtectionCurrent | 20.0 | R/W | 电流保护阈值 (A) |
| **0x0067** | 1 | UINT16 | AutoReclose | 0 | R/W | 自动重合闸 (0=禁用, 1=启用) |
| **0x0080** | 2 | Float32 | HistoryData | - | RO | 历史记录(循环缓冲) |

---

### API 操作示例

#### 1. 读取实时数据

**请求**:
```
Transaction ID: 0x0001
Protocol ID: 0x0000
Length: 0x0006
Unit ID: 0x01
Function Code: 0x04 (Read Input Registers)
Starting Address: 0x0000
Quantity: 0x0006 (读取6个寄存器 = 3个Float32)
```

**原始报文**:
```
00 01 00 00 00 06 01 04 00 00 00 06
```

**响应**:
```
00 01 00 00 00 0F 01 04 0C [12字节浮点数据]
```

**数据解析** (Big-Endian):
```python
import struct

# 假设响应数据为:
data = bytes.fromhex('43 D5 A8 7F')  # 电压值
voltage = struct.unpack('>f', data)[0]
print(f"电压: {voltage:.2f} V")  # 电压: 220.52 V
```

---

#### 2. 读取历史数据

**请求**:
```
Function Code: 0x04
Starting Address: 0x0080
Quantity: 0x0002 (读取1条历史记录)
```

**响应**:
```
[4字节时间戳 UINT32] [4字节电能值 Float32]
```

**循环读取**:
- 历史缓冲区大小: 300条记录
- 地址范围: `0x0080` - `0x0258`
- 每条记录占用2个寄存器(4字节)

---

#### 3. 控制继电器

**请求**:
```
Function Code: 0x06 (Write Single Register)
Register Address: 0x0064
Register Value: 0x0001 (ON)
```

**原始报文**:
```
00 02 00 00 00 06 01 06 00 64 00 01
```

**响应**:
```
00 02 00 00 00 06 01 06 00 64 00 01
```

---

#### 4. 设置电流保护阈值

**请求**:
```
Function Code: 0x10 (Write Multiple Registers)
Register Address: 0x0065
Register Quantity: 0x0002 (2个寄存器 = Float32)
Byte Count: 0x0004
Value: 0x41 A0 00 00 (20.0 A)
```

**原始报文**:
```
00 03 00 00 00 0B 01 10 00 65 00 02 04 41 A0 00 00
```

---

## 🌐 Web REST API

Web服务器运行在 `http://192.168.1.100:8080`

### 基础信息

| 参数 | 值 |
|:-----|:---|
| 协议 | HTTP/1.1 |
| 基础URL | `http://192.168.1.100:8080/api` |
| 数据格式 | JSON |
| 字符编码 | UTF-8 |

---

### API 端点

#### 1. 获取实时数据

```http
GET /api/data/realtime
```

**响应示例**:
```json
{
  "status": "success",
  "data": {
    "voltage": 220.52,
    "current": 5.15,
    "power": 1135.68,
    "energy": 12345.67,
    "relay": false,
    "uptime": 86400,
    "timestamp": 1702800000000
  }
}
```

**字段说明**:
| 字段 | 类型 | 单位 | 描述 |
|:-----|:-----|:----|:----|
| voltage | Float | V | 实时电压 |
| current | Float | A | 实时电流 |
| power | Float | W | 实时功率 |
| energy | Float | Wh | 累计电能 |
| relay | Boolean | - | 继电器状态 |
| uptime | Integer | s | 运行时间 |
| timestamp | Integer | ms | Unix时间戳(毫秒) |

---

#### 2. 获取历史数据

```http
GET /api/data/history?start={开始时间戳}&end={结束时间戳}&limit={数量}
```

**查询参数**:
| 参数 | 类型 | 必填 | 描述 |
|:-----|:-----|:----|:----|
| start | Integer | 否 | 开始时间戳(秒),默认24小时前 |
| end | Integer | 否 | 结束时间戳(秒),默认当前时间 |
| limit | Integer | 否 | 返回记录数,默认100,最大300 |

**响应示例**:
```json
{
  "status": "success",
  "count": 100,
  "data": [
    {
      "timestamp": 1702790400,
      "voltage": 220.1,
      "current": 5.0,
      "power": 1100.5,
      "energy": 12340.0
    },
    {
      "timestamp": 1702790460,
      "voltage": 220.3,
      "current": 5.1,
      "power": 1123.53,
      "energy": 12340.15
    }
  ]
}
```

---

#### 3. 控制继电器

```http
POST /api/control/relay
Content-Type: application/json
```

**请求体**:
```json
{
  "state": true
}
```

**参数说明**:
| 参数 | 类型 | 描述 |
|:-----|:-----|:----|
| state | Boolean | true=闭合, false=断开 |

**响应示例**:
```json
{
  "status": "success",
  "message": "继电器已闭合",
  "relay_state": true
}
```

**错误响应**:
```json
{
  "status": "error",
  "message": "设备通信失败",
  "error_code": 501
}
```

---

#### 4. 设置报警阈值

```http
POST /api/config/alarm
Content-Type: application/json
```

**请求体**:
```json
{
  "voltage_max": 270.0,
  "voltage_min": 170.0,
  "current_max": 25.0,
  "power_max": 5500.0
}
```

**响应示例**:
```json
{
  "status": "success",
  "message": "报警阈值已更新",
  "config": {
    "voltage_max": 270.0,
    "voltage_min": 170.0,
    "current_max": 25.0,
    "power_max": 5500.0
  }
}
```

---

#### 5. 上传固件

```http
POST /api/ota/upload
Content-Type: multipart/form-data
```

**表单数据**:
| 字段 | 类型 | 必填 | 描述 |
|:-----|:-----|:----|:----|
| file | File | 是 | 固件文件(.bin格式) |
| version | String | 否 | 版本号(可选) |

**响应示例**:
```json
{
  "status": "success",
  "message": "固件上传成功,设备重启中...",
  "firmware": {
    "size": 225280,
    "md5": "a1b2c3d4e5f6...",
    "version": "2.2.0"
  },
  "estimated_time": 30
}
```

---

#### 6. 获取设备信息

```http
GET /api/device/info
```

**响应示例**:
```json
{
  "status": "success",
  "device": {
    "model": "Smart Energy Terminal",
    "version": "2.2.0",
    "build_date": "2025-12-26",
    "mac": "02:03:04:05:06:07",
    "ip": "192.168.1.100",
    "uptime": 86400,
    "flash_used": 220300,
    "flash_total": 1048576,
    "ram_used": 119504,
    "ram_total": 131072
  }
}
```

---

### WebSocket API

实时数据推送服务: `ws://192.168.1.100:8080/ws`

#### 连接

```javascript
const ws = new WebSocket('ws://192.168.1.100:8080/ws');

ws.onopen = () => {
  console.log('WebSocket connected');
};

ws.onerror = (error) => {
  console.error('WebSocket error:', error);
};

ws.onclose = () => {
  console.log('WebSocket disconnected');
};
```

---

#### 消息格式

所有消息遵循以下格式:

```json
{
  "type": "消息类型",
  "payload": { /* 数据内容 */ },
  "timestamp": 1702800000000
}
```

---

#### 消息类型

**1. 实时数据推送**

```json
{
  "type": "realtime",
  "payload": {
    "voltage": 220.52,
    "current": 5.15,
    "power": 1135.68,
    "energy": 12345.67,
    "relay": false
  },
  "timestamp": 1702800000000
}
```

**推送频率**: 1秒/次

---

**2. 报警事件**

```json
{
  "type": "alarm",
  "payload": {
    "alarm_type": "over_current",
    "alarm_name": "过流报警",
    "current_value": 25.3,
    "threshold": 20.0,
    "severity": "critical"
  },
  "timestamp": 1702800000000
}
```

**报警类型**:
- `over_voltage` - 过压
- `under_voltage` - 欠压
- `over_current` - 过流
- `over_power` - 过功率
- `sensor_error` - 传感器故障

**严重级别**:
- `warning` - 警告
- `critical` - 严重

---

**3. 继电器状态变化**

```json
{
  "type": "relay_change",
  "payload": {
    "old_state": false,
    "new_state": true,
    "trigger": "manual"
  },
  "timestamp": 1702800000000
}
```

**触发方式**:
- `manual` - 手动控制
- `auto_protection` - 自动保护
- `auto_reclose` - 自动重合闸

---

**4. 设备状态更新**

```json
{
  "type": "device_status",
  "payload": {
    "system_status": "running",
    "memory_usage": 91.2,
    "cpu_usage": 45.3,
    "temperature": 52.5
  },
  "timestamp": 1702800000000
}
```

---

**5. OTA升级进度**

```json
{
  "type": "ota_progress",
  "payload": {
    "stage": "writing_flash",
    "progress": 45,
    "total": 100,
    "status": "upgrading"
  },
  "timestamp": 1702800000000
}
```

**升级阶段**:
- `uploading` - 上传中
- `verifying` - 校验中
- `writing_flash` - 写入Flash
- `rebooting` - 重启中
- `completed` - 完成

---

## 🔴 错误代码

### Modbus 异常码

| 代码 | 名称 | 描述 |
|:----:|:-----|:----|
| 0x01 | Illegal Function | 功能码不支持 |
| 0x02 | Illegal Data Address | 寄存器地址非法 |
| 0x03 | Illegal Data Value | 数据值非法 |
| 0x04 | Slave Device Failure | 设备故障 |
| 0x05 | Acknowledge | 需要较长处理时间 |
| 0x06 | Slave Device Busy | 设备忙碌 |

---

### HTTP 状态码

| 状态码 | 描述 |
|:------:|:----|
| 200 | 请求成功 |
| 400 | 请求参数错误 |
| 404 | 接口不存在 |
| 500 | 服务器内部错误 |
| 503 | 设备通信失败 |

---

### 业务错误码

| 错误码 | 描述 |
|:------:|:----|
| 1000 | 参数缺失 |
| 1001 | 参数类型错误 |
| 1002 | 参数值超出范围 |
| 2000 | 设备离线 |
| 2001 | Modbus通信失败 |
| 2002 | 寄存器读取失败 |
| 2003 | 寄存器写入失败 |
| 3000 | 固件文件格式错误 |
| 3001 | 固件校验失败 |
| 3002 | Flash写入失败 |
| 4000 | 未授权访问 |

---

## 📝 示例代码

### Python示例

```python
from pymodbus.client import ModbusTcpClient
import struct

# 连接设备
client = ModbusTcpClient('192.168.1.100', port=502)
client.connect()

# 1. 读取电压
result = client.read_input_registers(0x0000, 2, unit=1)
if not result.isError():
    # 将2个16位寄存器转为32位浮点数
    voltage_bytes = struct.pack('>HH', result.registers[0], result.registers[1])
    voltage = struct.unpack('>f', voltage_bytes)[0]
    print(f"电压: {voltage:.2f} V")

# 2. 控制继电器
result = client.write_register(0x0064, 0x0001, unit=1)
print(f"继电器已闭合")

# 3. 设置电流阈值
# 20.0A = 0x41A00000 (IEEE-754)
current_bytes = struct.pack('>f', 20.0)
registers = [struct.unpack('>H', current_bytes[0:2])[0],
             struct.unpack('>H', current_bytes[2:4])[0]]
result = client.write_registers(0x0065, registers, unit=1)
print(f"电流阈值已设置为20.0A")

client.close()
```

---

### JavaScript示例 (浏览器)

```javascript
// 1. 获取实时数据
async function getRealtimeData() {
  const response = await fetch('http://192.168.1.100:8080/api/data/realtime');
  const data = await response.json();

  console.log(`电压: ${data.data.voltage} V`);
  console.log(`电流: ${data.data.current} A`);
  console.log(`功率: ${data.data.power} W`);
}

// 2. 控制继电器
async function setRelay(state) {
  const response = await fetch('http://192.168.1.100:8080/api/control/relay', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ state: state })
  });

  const result = await response.json();
  console.log(result.message);
}

// 3. WebSocket连接
const ws = new WebSocket('ws://192.168.1.100:8080/ws');

ws.onmessage = (event) => {
  const message = JSON.parse(event.data);

  if (message.type === 'realtime') {
    console.log('实时数据:', message.payload);
  } else if (message.type === 'alarm') {
    console.log('报警:', message.payload);
  }
};

// 调用示例
getRealtimeData();
setRelay(true);  // 闭合继电器
```

---

### Node.js示例

```javascript
const ModbusRTU = require('modbus-serial');

// 创建Modbus TCP客户端
const client = new ModbusRTU();

async function main() {
  try {
    // 连接设备
    await client.connectTCP('192.168.1.100', { port: 502 });

    // 读取实时数据
    const data = await client.readInputRegisters(0x0000, 6);
    console.log('寄存器值:', data.data);

    // 控制继电器
    await client.writeRegister(0x0064, 0x0001);
    console.log('继电器已闭合');

    // 断开连接
    client.close();
  } catch (err) {
    console.error('错误:', err);
  }
}

main();
```

---

### Curl示例 (命令行)

```bash
# 1. 获取实时数据
curl http://192.168.1.100:8080/api/data/realtime

# 2. 闭合继电器
curl -X POST http://192.168.1.100:8080/api/control/relay \
  -H "Content-Type: application/json" \
  -d '{"state": true}'

# 3. 设置报警阈值
curl -X POST http://192.168.1.100:8080/api/config/alarm \
  -H "Content-Type: application/json" \
  -d '{"current_max": 25.0, "voltage_max": 270.0}'

# 4. 上传固件
curl -X POST http://192.168.1.100:8080/api/ota/upload \
  -F "file=@SmartEnergy_Monitor.bin" \
  -F "version=2.2.0"

# 5. 获取设备信息
curl http://192.168.1.100:8080/api/device/info
```

---

## 🔗 相关文档

- [Modbus通信协议](Modbus通信协议.md) - Modbus协议详细说明
- [Web面板使用指南](Web面板使用指南.md) - Web界面使用说明
- [故障排查指南](故障排查指南.md) - API调试帮助

---

**最后更新**: 2025-12-26
**维护者**: Smart Energy Team
**版本**: V2.2
