# Web 管理面板使用指南

Smart Energy Terminal 提供了基于 Web 的管理面板,通过浏览器即可实现实时监控、参数配置和固件升级。

---

## 📋 目录

- [功能概述](#功能概述)
- [快速开始](#快速开始)
- [功能详解](#功能详解)
- [API接口](#api接口)
- [部署配置](#部署配置)
- [常见问题](#常见问题)

---

## 🎯 功能概述

### 主要功能

| 功能模块 | 描述 |
|:--------|:-----|
| **实时监控** | 电压、电流、功率、电能实时数据展示 |
| **历史曲线** | 可视化历史能耗曲线,支持时间范围选择 |
| **设备控制** | 继电器开关控制,自动重合闸配置 |
| **报警配置** | 过压/欠压/过流/过功率阈值设置 |
| **Modbus调试** | 寄存器读写测试工具 |
| **固件升级** | OTA固件上传和升级管理 |
| **系统状态** | 运行时间、内存使用、网络状态 |

### 技术架构

```
┌─────────────────────────────────────────┐
│         Web Browser (前端)              │
│  HTML5 + CSS3 + JavaScript + Chart.js   │
└──────────────┬──────────────────────────┘
               │ HTTP/WebSocket
               ▼
┌─────────────────────────────────────────┐
│      Node.js Server (后端)              │
│   Express + Socket.io + modbus-serial   │
└──────────────┬──────────────────────────┘
               │ Modbus TCP
               ▼
┌─────────────────────────────────────────┐
│    Smart Energy Terminal (设备)         │
│   Modbus TCP Server @ 192.168.1.100:502 │
└─────────────────────────────────────────┘
```

---

## 🚀 快速开始

### 1. 环境准备

**系统要求**:
- Node.js 16.x 或更高版本
- npm 7.x 或更高版本
- 网络连接到设备(192.168.1.100)

**安装Node.js**:
```bash
# Ubuntu/Debian
sudo apt install nodejs npm

# macOS
brew install node

# Windows
# 从 https://nodejs.org 下载安装包
```

---

### 2. 安装依赖

```bash
# 进入web目录
cd web

# 安装项目依赖
npm install
```

**依赖包说明**:
- `express` - Web服务器框架
- `modbus-serial` - Modbus TCP客户端
- `ws` - WebSocket服务器(实时数据推送)

---

### 3. 配置连接

编辑 `src/config.js`:

```javascript
module.exports = {
    // 设备IP地址
    deviceIp: '192.168.1.30',

    // Modbus TCP端口
    modbusPort: 502,

    // Web服务器端口
    webPort: 8080,

    // 数据刷新间隔(毫秒)
    refreshInterval: 1000
};
```

---

### 4. 启动服务

```bash
# 开发模式(支持热重载)
npm run dev

# 生产模式
npm start
```

**预期输出**:
```
Smart Energy Web Dashboard
Server running at: http://localhost:8080
Connected to device: 192.168.1.100:502
WebSocket server started
```

---

### 5. 访问界面

打开浏览器,访问:

- **本地**: http://localhost:8080
- **远程**: http://192.168.1.x:8080 (将x替换为电脑IP)

---

## 📖 功能详解

### 1. 实时监控页面

**位置**: 首页 `/`

**显示内容**:
- 实时电压 (V)
- 实时电流 (A)
- 实时功率 (W)
- 累计电能 (Wh)
- 设备运行时间
- 继电器状态

**更新机制**:
- WebSocket推送,1秒刷新一次
- 无需手动刷新页面

**状态指示**:
- 🟢 绿色 - 正常
- 🔴 红色 - 报警
- 🟡 黄色 - 警告

---

### 2. 历史曲线页面

**位置**: `/history`

**功能**:
1. 选择时间范围:
   - 最近1小时
   - 今天
   - 最近7天
   - 最近30天
   - 自定义

2. 显示曲线:
   - 电压曲线
   - 电流曲线
   - 功率曲线
   - 电能累计曲线

3. 图表交互:
   - 缩放(鼠标滚轮)
   - 平移(拖拽)
   - 数据点提示(鼠标悬停)

**数据来源**:
- 从Modbus寄存器读取历史数据
- 或从设备Flash导出CSV

---

### 3. 设备控制页面

**位置**: `/control`

#### 3.1 继电器控制

```
┌───────────────────────┐
│   继电器状态: OFF     │
│   [ 闭合 ] [ 断开 ]   │
└───────────────────────┘
```

**操作**:
1. 点击"闭合"按钮 - 发送 `0x06 0064 0001`
2. 点击"断开"按钮 - 发送 `0x06 0064 0000`
3. 查看状态变化

#### 3.2 自动重合闸配置

```
┌──────────────────────────┐
│ 自动重合闸: [启用] [禁用]│
│ 保护阈值: 20.00 A        │
│ [ 保存设置 ]             │
└──────────────────────────┘
```

**寄存器映射**:
- 自动重合闸: `0x0067` (0=禁用, 1=启用)
- 保护电流: `0x0065` (Float, 单位A)

---

### 4. 报警配置页面

**位置**: `/alarm`

**配置项**:

| 参数 | 寄存器地址 | 范围 | 默认值 |
|:-----|:----------|:-----|:------|
| 过压阈值(V) | - | 0-300 | 260.0 |
| 欠压阈值(V) | - | 0-300 | 180.0 |
| 过流阈值(A) | 0x0065 | 0-50 | 20.0 |
| 过功率阈值(W) | - | 0-5000 | 5000.0 |

**操作流程**:
1. 修改阈值
2. 点击"应用"按钮
3. 确认成功提示

---

### 5. Modbus调试工具

**位置**: `/debug`

**功能**:
- 读取寄存器 (FC03/FC04)
- 写入单个寄存器 (FC06)
- 写入多个寄存器 (FC10)
- 查看原始报文

**示例**:
```
读取请求:
  功能码: 04 (Read Input Registers)
  起始地址: 0000
  寄存器数量: 0006

响应:
  00 01 02 03 04 05 (电压 Float)
  06 07 08 09 (电流 Float)
  ...
```

---

### 6. 固件升级页面

**位置**: `/ota`

**升级流程**:

1. **准备固件**
   ```bash
   # 将ELF转换为BIN
   arm-none-eabi-objcopy -O binary \
     build/Debug/SmartEnergy_Monitor.elf \
     SmartEnergy_Monitor.bin
   ```

2. **上传固件**
   - 点击"选择文件"
   - 选择 `.bin` 文件
   - 点击"上传"

3. **升级过程**
   ```
   [████████████████████] 100%
   文件大小: 220 KB
   CRC32校验: 0x12345678 ✓
   写入备份分区... ✓
   设置升级标志... ✓
   设备重启中...
   ```

4. **验证升级**
   - 等待约30秒
   - 刷新页面
   - 查看版本号

**注意事项**:
- 升级期间请勿断电
- 升级失败会自动回滚
- 保留原固件备份

---

## 🔌 API接口文档

### RESTful API

#### 1. 获取实时数据

```http
GET /api/data/realtime

Response:
{
  "voltage": 220.5,
  "current": 5.2,
  "power": 1146.6,
  "energy": 12345.67,
  "relay": false,
  "timestamp": 1702800000000
}
```

#### 2. 获取历史数据

```http
GET /api/data/history?start=1702790400&end=1702876800

Response:
{
  "data": [
    {"timestamp": 1702790400, "voltage": 220.1, "current": 5.0},
    {"timestamp": 1702790460, "voltage": 220.3, "current": 5.1},
    ...
  ]
}
```

#### 3. 控制继电器

```http
POST /api/control/relay
Content-Type: application/json

{
  "state": true  // true=闭合, false=断开
}

Response:
{
  "success": true,
  "message": "继电器已闭合"
}
```

#### 4. 设置报警阈值

```http
POST /api/config/alarm
Content-Type: application/json

{
  "current_max": 25.0,
  "voltage_max": 270.0,
  "voltage_min": 170.0
}

Response:
{
  "success": true,
  "message": "报警阈值已更新"
}
```

#### 5. 上传固件

```http
POST /api/ota/upload
Content-Type: multipart/form-data

file: SmartEnergy_Monitor.bin

Response:
{
  "success": true,
  "size": 225280,
  "crc32": "A1B2C3D4",
  "message": "固件上传成功,设备重启中..."
}
```

---

### WebSocket事件

#### 连接

```javascript
const ws = new WebSocket('ws://192.168.1.100:8080');

ws.onopen = () => {
  console.log('WebSocket connected');
};
```

#### 实时数据推送

```javascript
ws.onmessage = (event) => {
  const data = JSON.parse(event.data);

  if (data.type === 'realtime') {
    console.log('电压:', data.payload.voltage);
    console.log('电流:', data.payload.current);
  }
};

// 接收数据示例
{
  "type": "realtime",
  "payload": {
    "voltage": 220.5,
    "current": 5.2,
    "power": 1146.6,
    "energy": 12345.67,
    "timestamp": 1702800000000
  }
}
```

#### 报警通知

```javascript
// 报警事件
{
  "type": "alarm",
  "payload": {
    "alarm_type": "over_current",
    "value": 25.3,
    "threshold": 20.0,
    "timestamp": 1702800000000
  }
}
```

---

## 🔧 部署配置

### 生产环境部署

#### 1. 使用PM2守护进程

```bash
# 安装PM2
npm install -g pm2

# 启动应用
pm2 start src/server.js --name smart-energy-web

# 设置开机自启
pm2 startup
pm2 save

# 查看状态
pm2 status

# 查看日志
pm2 logs smart-energy-web
```

#### 2. 反向代理配置(Nginx)

```nginx
server {
    listen 80;
    server_name energy.example.com;

    location / {
        proxy_pass http://localhost:8080;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host $host;
        proxy_cache_bypass $http_upgrade;
    }

    # WebSocket代理
    location /ws {
        proxy_pass http://localhost:8080;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection "Upgrade";
    }
}
```

#### 3. Docker部署(可选)

```dockerfile
# Dockerfile
FROM node:16-alpine

WORKDIR /app
COPY package*.json ./
RUN npm install --production
COPY . .

EXPOSE 8080
CMD ["node", "src/server.js"]
```

```bash
# 构建镜像
docker build -t smart-energy-web .

# 运行容器
docker run -d \
  -p 8080:8080 \
  --name smart-energy-web \
  smart-energy-web
```

---

## ❓ 常见问题

### Q1: 无法连接到设备

**检查清单**:
- [ ] 设备已开机,网络正常
- [ ] 电脑IP在 `192.168.1.x` 网段
- [ ] ping `192.168.1.100` 成功
- [ ] Modbus端口502未被占用
- [ ] 防火墙允许8080端口

---

### Q2: 数据更新慢或不更新

**可能原因**:
1. 网络延迟高
2. 设备Modbus任务繁忙
3. 刷新间隔设置过大

**解决方案**:
- 调整 `refreshInterval` (默认1000ms)
- 检查设备CPU占用率
- 查看浏览器控制台错误信息

---

### Q3: 固件升级失败

**常见错误**:

| 错误 | 原因 | 解决方案 |
|:-----|:-----|:---------|
| "文件格式错误" | 上传了ELF/HEX文件 | 需转换为BIN格式 |
| "CRC校验失败" | 文件损坏 | 重新编译固件 |
| "写入Flash失败" | 存储空间不足 | 检查Flash分区 |
| "设备无响应" | 网络中断 | 检查网络连接 |

---

### Q4: 历史曲线不显示

**检查**:
1. 浏览器控制台是否有JavaScript错误
2. Chart.js库是否正确加载
3. Modbus读取历史数据是否成功
4. 数据格式是否正确

---

### Q5: WebSocket连接断开

**可能原因**:
- 网络不稳定
- 服务器重启
- 浏览器进入休眠

**自动重连**:
```javascript
const ws = new WebSocket('ws://localhost:8080');

ws.onclose = () => {
  console.log('连接断开,3秒后重连...');
  setTimeout(() => location.reload(), 3000);
};
```

---

## 🔗 相关文档

- [Modbus通信协议](Modbus通信协议.md) - Modbus寄存器详细说明
- [故障排查指南](故障排查指南.md) - 常见问题解决
- [开发指南](开发指南.md) - 开发环境配置

---

**最后更新**: 2025-12-26
**维护者**: Smart Energy Team
**版本**: V1.0.0
