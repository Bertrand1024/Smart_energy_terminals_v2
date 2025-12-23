/**
 * Smart Energy Terminal - Web Server
 * Node.js + Express + Modbus TCP + WebSocket
 */

const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const ModbusRTU = require('modbus-serial');
const path = require('path');

// ============ Configuration ============
const CONFIG = {
    webPort: 3000,
    deviceIP: '192.168.1.30',
    devicePort: 502,
    pollingInterval: 500  // ms
};

// ============ Express App ============
const app = express();
const server = http.createServer(app);

// Serve static files
app.use(express.static(path.join(__dirname, '../public')));
app.use(express.json());

// ============ Modbus Client ============
const modbusClient = new ModbusRTU();
let modbusConnected = false;
let deviceData = {
    voltage: 0,
    current: 0,
    power: 0,
    energy: 0,
    alarm: false,
    relay: false,
    threshold: 20.0,
    autoReclose: false,
    timestamp: Date.now()
};

// Connect to Modbus device
async function connectModbus() {
    try {
        await modbusClient.connectTCP(CONFIG.deviceIP, { port: CONFIG.devicePort });
        modbusClient.setID(1);
        modbusConnected = true;
        console.log(`[Modbus] Connected to ${CONFIG.deviceIP}:${CONFIG.devicePort}`);
    } catch (err) {
        modbusConnected = false;
        console.error('[Modbus] Connection failed:', err.message);
        setTimeout(connectModbus, 5000);
    }
}

// Read device data via Modbus
async function pollDeviceData() {
    if (!modbusConnected) return;
    
    try {
        // Read Input Registers (Function 0x04) - Addresses 0-11
        const data = await modbusClient.readInputRegisters(0, 12);
        
        // Parse Float32 values (Big Endian)
        const buffer = Buffer.alloc(24);
        for (let i = 0; i < 12; i++) {
            buffer.writeUInt16BE(data.data[i], i * 2);
        }
        
        deviceData.voltage = buffer.readFloatBE(0);
        deviceData.current = buffer.readFloatBE(4);
        deviceData.power = buffer.readFloatBE(8);
        deviceData.energy = buffer.readFloatBE(12);
        deviceData.timestamp = Date.now();
        
        // Read Holding Registers for settings (100-103)
        try {
            const holding = await modbusClient.readHoldingRegisters(100, 4);
            deviceData.relay = holding.data[0] === 1;
            
            // Threshold is float at register 101-102
            const threshBuf = Buffer.alloc(4);
            threshBuf.writeUInt16BE(holding.data[1], 0);
            threshBuf.writeUInt16BE(holding.data[2], 2);
            deviceData.threshold = threshBuf.readFloatBE(0);
            
            deviceData.autoReclose = holding.data[3] === 1;
        } catch (e) {
            // Ignore if not available
        }
        
    } catch (err) {
        console.error('[Modbus] Read error:', err.message);
        modbusConnected = false;
        setTimeout(connectModbus, 5000);
    }
}

// ============ WebSocket Server ============
const wss = new WebSocket.Server({ server });

wss.on('connection', (ws) => {
    console.log('[WS] Client connected');
    
    // Send current data immediately
    ws.send(JSON.stringify({ type: 'data', ...deviceData, connected: modbusConnected }));
    
    ws.on('message', async (message) => {
        try {
            const cmd = JSON.parse(message);
            console.log('[WS] Command:', cmd);
            
            if (!modbusConnected) {
                ws.send(JSON.stringify({ type: 'error', message: 'Device not connected' }));
                return;
            }
            
            if (cmd.action === 'setRelay') {
                await modbusClient.writeRegister(0x64, cmd.value ? 1 : 0);
                deviceData.relay = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setRelay', value: cmd.value }));
            } 
            else if (cmd.action === 'setThreshold') {
                // Write float as two registers using Function 0x10
                const buf = Buffer.alloc(4);
                buf.writeFloatBE(cmd.value, 0);
                await modbusClient.writeRegisters(0x65, [buf.readUInt16BE(0), buf.readUInt16BE(2)]);
                deviceData.threshold = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setThreshold', value: cmd.value }));
            }
            else if (cmd.action === 'setAutoReclose') {
                await modbusClient.writeRegister(0x67, cmd.value ? 1 : 0);
                deviceData.autoReclose = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setAutoReclose', value: cmd.value }));
            }
            else if (cmd.action === 'resetEnergy') {
                // Write 1 to register 0x68 to trigger energy reset
                await modbusClient.writeRegister(0x68, 1);
                deviceData.energy = 0;
                ws.send(JSON.stringify({ type: 'success', action: 'resetEnergy' }));
            }
        } catch (err) {
            console.error('[WS] Command error:', err.message);
            ws.send(JSON.stringify({ type: 'error', message: err.message }));
        }
    });
    
    ws.on('close', () => {
        console.log('[WS] Client disconnected');
    });
});

// Broadcast data to all WebSocket clients
function broadcastData() {
    const data = JSON.stringify({ type: 'data', ...deviceData, connected: modbusConnected });
    wss.clients.forEach((client) => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(data);
        }
    });
}

// ============ REST API ============
app.get('/api/status', (req, res) => {
    res.json({ ...deviceData, connected: modbusConnected });
});

app.post('/api/relay', async (req, res) => {
    try {
        const { state } = req.body;
        await modbusClient.writeRegister(100, state ? 1 : 0);
        deviceData.relay = state;
        res.json({ success: true, relay: state });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.post('/api/threshold', async (req, res) => {
    try {
        const { value } = req.body;
        const buf = Buffer.alloc(4);
        buf.writeFloatBE(value, 0);
        await modbusClient.writeRegisters(101, [buf.readUInt16BE(0), buf.readUInt16BE(2)]);
        deviceData.threshold = value;
        res.json({ success: true, threshold: value });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.post('/api/energy/reset', async (req, res) => {
    try {
        await modbusClient.writeRegister(104, 1);
        deviceData.energy = 0;
        res.json({ success: true });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.get('/api/config', (req, res) => {
    res.json({
        deviceIP: CONFIG.deviceIP,
        pollingInterval: CONFIG.pollingInterval,
        connected: modbusConnected
    });
});

// ============ Start Server ============
async function start() {
    console.log('');
    console.log('╔═══════════════════════════════════════════════════╗');
    console.log('║      Smart Energy Terminal - Web Dashboard        ║');
    console.log('╚═══════════════════════════════════════════════════╝');
    console.log('');
    
    // Start web server
    server.listen(CONFIG.webPort, () => {
        console.log(`[Web] Server running at http://localhost:${CONFIG.webPort}`);
    });
    
    // Connect to device
    await connectModbus();
    
    // Start polling loop
    setInterval(async () => {
        await pollDeviceData();
        broadcastData();
    }, CONFIG.pollingInterval);
    
    console.log('[System] Ready');
}

start();
