# Smart Energy Terminal - Web Dashboard

基于 Node.js 的远程监控与控制面板，通过 Modbus TCP 与 STM32 设备通信。

## 快速启动

```bash
cd web
npm install
npm start
```

访问 http://localhost:3000

## 架构

```
┌─────────────┐     Modbus TCP     ┌────────────────────┐     WebSocket     ┌─────────────┐
│   STM32     │ ◄────────────────► │   Node.js Server   │ ◄───────────────► │   浏览器     │
│ 192.168.1.30│     Port 502       │   localhost:3000   │     Port 3000     │             │
└─────────────┘                    └────────────────────┘                   └─────────────┘
```

## 功能

### 实时监控
- 电压 / 电流 / 功率 / 电能 实时显示
- Canvas 电流波形图 (10秒历史)
- 报警状态指示

### 远程控制
| 功能 | 描述 | Modbus 寄存器 |
|------|------|---------------|
| 继电器控制 | 开/关切换 | 0x64 (100) |
| 报警阈值 | 电流阈值设置 | 0x65-66 (101-102) Float |
| 能量清零 | 累计电能重置 | 0x68 (104) 写1触发 |

## 配置

编辑 `src/server.js` 中的 CONFIG：

```javascript
const CONFIG = {
    webPort: 3000,              // Web 服务端口
    deviceIP: '192.168.1.30',   // 设备 IP
    devicePort: 502,            // Modbus TCP 端口
    pollingInterval: 500        // 数据刷新间隔 (ms)
};
```

## 目录结构

```
web/
├── package.json        # 依赖配置
├── README.md           # 本文档
├── src/
│   └── server.js       # Node.js 后端 (Express + Modbus + WebSocket)
└── public/
    ├── index.html      # 主页面
    ├── css/
    │   └── style.css   # 样式
    └── js/
        └── app.js      # 前端逻辑
```

## 技术栈

- **后端**: Node.js, Express, modbus-serial, ws
- **前端**: HTML5, CSS3, JavaScript (原生)
- **通信**: Modbus TCP, WebSocket

## 依赖

```json
{
  "express": "^4.18.2",
  "modbus-serial": "^8.0.16",
  "ws": "^8.14.2"
}
```

## API

### WebSocket 消息格式

**服务端 → 客户端 (数据推送)**
```json
{
  "type": "data",
  "voltage": 3.28,
  "current": 0.01385,
  "power": 0.04544,
  "energy": 0.123,
  "relay": true,
  "threshold": 20.0,
  "connected": true
}
```

**客户端 → 服务端 (控制命令)**
```json
{ "action": "setRelay", "value": true }
{ "action": "setThreshold", "value": 15.0 }
{ "action": "resetEnergy", "value": true }
```

### REST API

| 方法 | 路径 | 描述 |
|------|------|------|
| GET | `/api/status` | 获取当前状态 |
| POST | `/api/relay` | 设置继电器 |
| POST | `/api/threshold` | 设置阈值 |
| POST | `/api/energy/reset` | 能量清零 |
