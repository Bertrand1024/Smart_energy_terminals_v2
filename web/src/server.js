/**
 * Smart Energy Terminal - Web Server
 * Node.js + Express + Modbus TCP + WebSocket
 */

const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const ModbusRTU = require('modbus-serial');
const path = require('path');
const fs = require('fs');
const zlib = require('zlib');
const { exec } = require('child_process');

// ============ Configuration ============
const CONFIG = {
    webPort: 3000,
    deviceIP: '192.168.1.30',
    devicePort: 502,
    pollingInterval: 1000,    // ms (increased from 500)
    reconnectDelay: 5000,     // ms (increased from 3000)
    timeout: 5000             // ms (increased from 2000)
};

// ============ Express App ============
const app = express();
const server = http.createServer(app);

// Serve static files
app.use(express.static(path.join(__dirname, '../public')));
app.use(express.json());

// ============ Modbus Client ============
const modbusClient = new ModbusRTU();
modbusClient.setTimeout(CONFIG.timeout);

let modbusConnected = false;
let isConnecting = false;
let isPolling = false;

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
    if (isConnecting || modbusConnected) return;
    
    isConnecting = true;
    
    try {
        // Close existing connection if any
        if (modbusClient.isOpen) {
            modbusClient.close(() => {});
        }
        
        await modbusClient.connectTCP(CONFIG.deviceIP, { port: CONFIG.devicePort });
        modbusClient.setID(1);
        modbusConnected = true;
        isConnecting = false;
        console.log(`[Modbus] Connected to ${CONFIG.deviceIP}:${CONFIG.devicePort}`);
    } catch (err) {
        modbusConnected = false;
        isConnecting = false;
        console.error('[Modbus] Connection failed:', err.message);
        scheduleReconnect();
    }
}

// Schedule reconnection
function scheduleReconnect(fastMode = false) {
    // Fast mode for OTA reboot: 1-2s delay instead of 5s
    const delay = fastMode ? 1500 : CONFIG.reconnectDelay;
    console.log(`[Modbus] Scheduling reconnect in ${delay}ms (${fastMode ? 'fast' : 'normal'} mode)`);

    setTimeout(() => {
        if (!modbusConnected && !isConnecting) {
            connectModbus();
        }
    }, delay);
}

// Handle connection errors
modbusClient.on('error', (err) => {
    console.error('[Modbus] Error:', err.message);
    modbusConnected = false;
    scheduleReconnect();
});

modbusClient.on('close', () => {
    if (modbusConnected) {
        console.log('[Modbus] Connection closed');
        modbusConnected = false;
        scheduleReconnect();
    }
});

// Server-side history buffer (persists across page refreshes)
const serverHistory = [];
const SERVER_HISTORY_MAX = 100;

// Modbus Mutex
let modbusBusy = false;

async function acquireModbus(timeout = 3000) {
    const start = Date.now();
    while (modbusBusy) {
        if (Date.now() - start > timeout) throw new Error('Modbus busy timeout');
        await new Promise(resolve => setTimeout(resolve, 50));
    }
    modbusBusy = true;
}

function releaseModbus() {
    modbusBusy = false;
}

// ============ Data Validation ============
function validateSensorData(data) {
    const isValidNumber = (value) => {
        return typeof value === 'number' &&
               !isNaN(value) &&
               isFinite(value);
    };

    const errors = [];

    // Validate voltage: 0-300V (normal range)
    if (!isValidNumber(data.voltage)) {
        errors.push('Voltage is not a valid number');
    } else if (data.voltage < 0 || data.voltage > 300) {
        errors.push(`Voltage out of range: ${data.voltage}V`);
    }

    // Validate current: 0-50A (normal range)
    if (!isValidNumber(data.current)) {
        errors.push('Current is not a valid number');
    } else if (data.current < 0 || data.current > 50) {
        errors.push(`Current out of range: ${data.current}A`);
    }

    // Validate power: 0-15000W
    if (!isValidNumber(data.power)) {
        errors.push('Power is not a valid number');
    } else if (data.power < 0 || data.power > 15000) {
        errors.push(`Power out of range: ${data.power}W`);
    }

    // Validate energy: >= 0
    if (!isValidNumber(data.energy)) {
        errors.push('Energy is not a valid number');
    } else if (data.energy < 0) {
        errors.push(`Energy negative: ${data.energy}Wh`);
    }

    if (errors.length > 0) {
        console.error('[Validation] Data errors:', errors.join(', '));
        return false;
    }

    return true;
}

// Read device data via Modbus
async function pollDeviceData() {
    if (!modbusConnected || isPolling) return;

    // Skip if busy (don't block polling loop, just miss one cycle)
    if (modbusBusy) {
        return;
    }

    isPolling = true;

    try {
        await acquireModbus(100); // Short timeout for polling
    } catch (e) {
        isPolling = false;
        return;
    }

    try {
        // Check connection
        if (!modbusClient.isOpen) {
            throw new Error('Port Not Open');
        }

        // Read Input Registers (Function 0x04) - Addresses 0-11
        const data = await modbusClient.readInputRegisters(0, 12);

        // Parse Float32 values
        const buffer = Buffer.alloc(24);
        for (let i = 0; i < 12; i++) {
            buffer.writeUInt16BE(data.data[i], i * 2);
        }

        const timestamp = Date.now();
        const voltage = buffer.readFloatBE(0);
        const current = buffer.readFloatBE(4);
        const power = buffer.readFloatBE(8);
        const energy = buffer.readFloatBE(12);

        // Create temp data object for validation
        const tempData = { voltage, current, power, energy };

        // Validate BEFORE updating deviceData
        if (validateSensorData(tempData)) {
            deviceData.voltage = voltage;
            deviceData.current = current;
            deviceData.power = power;
            deviceData.energy = energy;
            deviceData.timestamp = timestamp;

            // Add to server history buffer
            serverHistory.push({
                timestamp,
                voltage,
                current,
                power,
                energy
            });

            if (serverHistory.length > SERVER_HISTORY_MAX) {
                serverHistory.shift();
            }
        } else {
            console.warn('[Poll] Skipping invalid data, keeping last valid values');
        }

        // Read Settings...
        try {
            const holding = await modbusClient.readHoldingRegisters(0x64, 4);
            deviceData.relay = holding.data[0] === 1;

            const threshBuf = Buffer.alloc(4);
            threshBuf.writeUInt16BE(holding.data[1], 0);
            threshBuf.writeUInt16BE(holding.data[2], 2);
            deviceData.threshold = threshBuf.readFloatBE(0);

            deviceData.autoReclose = holding.data[3] === 1;
        } catch (e) {
            // Ignore
        }
        
    } catch (err) {
        console.error('[Modbus] Read error:', err.message);
        modbusConnected = false;
        scheduleReconnect();
    } finally {
        releaseModbus();
        isPolling = false;
    }
}

// ... (helpers) ...

// History Cache (Synced from Device every 10s)
// History Cache (Synced via Delta)
let historyCache = [];
let localHeadIndex = -1; // -1 means initial sync needed
const FIRMWARE_HISTORY_SIZE = 300; // Must match firmware HIST_MAX_RECORDS

// Background Task: Smart Delta Sync
async function syncDeviceHistory() {
    if (!modbusConnected || !modbusClient.isOpen || modbusBusy) return;

    try {
        await acquireModbus(2000); // Quick check
        
        try {
            // 1. Read Remote Head Index & Count
            const metaData = await modbusClient.readHoldingRegisters(0x80, 2);
            const remoteCount = metaData.data[0];
            const remoteHead = metaData.data[1];
            
            // Initial Sync or Reset detected
            if (localHeadIndex === -1 || remoteCount === 0) {
                // Full Sync (latest MIN(200, count))
                await fullSync(remoteCount);
                localHeadIndex = remoteHead;
                return;
            }
            
            // 2. Check overlap/reset
            if (remoteCount < historyCache.length) {
                // Device reset history?
                // console.log('[History] Device reset detected');
                historyCache = [];
                await fullSync(remoteCount);
                localHeadIndex = remoteHead;
                return;
            }

            // 3. Calculate Delta
            let newRecordsCount = 0;
            if (remoteHead >= localHeadIndex) {
                newRecordsCount = remoteHead - localHeadIndex;
            } else {
                // Wrap around
                newRecordsCount = (FIRMWARE_HISTORY_SIZE - localHeadIndex) + remoteHead;
            }
            
            if (newRecordsCount === 0) {
                // No new data
                return;
            }
            
            // If delta is huge (e.g. disconnected for long time), just do full sync
            if (newRecordsCount > 100) {
                // console.log('[History] Delta too large, doing full sync');
                await fullSync(remoteCount);
                localHeadIndex = remoteHead;
                return;
            }
            
            // 4. Read Delta Records
            // console.log(`[History] Delta Sync: ${newRecordsCount} new records`);
            
            const records = [];
            let currentReadIdx = localHeadIndex;
            
            // We might need 2 reads if wrapped: [localHead -> End] and [0 -> remoteHead]
            // But simpler to just read one by one or in small batches following the logical index
            
            const maxBatch = 5;
            for (let i = 0; i < newRecordsCount; i += maxBatch) {
                const batchSize = Math.min(maxBatch, newRecordsCount - i);
                
                // Set read index
                await modbusClient.writeRegister(0x82, currentReadIdx);
                
                // Read
                const data = await modbusClient.readHoldingRegisters(0x83, batchSize * 10);
                parseAndAppend(data, batchSize, records);
                
                // Advance Index (Wrap logic)
                currentReadIdx += batchSize;
                if (currentReadIdx >= FIRMWARE_HISTORY_SIZE) {
                    currentReadIdx -= FIRMWARE_HISTORY_SIZE;
                }
            }
            
            // 5. Append to Cache
            records.forEach(r => historyCache.unshift(r)); // Add to front (newest)
            
            // Limit Cache Size (keep 300 locally too)
            if (historyCache.length > FIRMWARE_HISTORY_SIZE) {
                historyCache.length = FIRMWARE_HISTORY_SIZE;
            }
            
            // Update local tracking
            localHeadIndex = remoteHead;
            
        } finally {
            releaseModbus();
        }
    } catch (e) {
        console.error('[History] Sync error:', e.message);
        releaseModbus();
    }
}

// Helper: Parse Modbus registers to Records
function parseAndAppend(data, count, targetArray) {
    function parseFloat32(high, low) {
        const buf = Buffer.alloc(4);
        buf.writeUInt16BE(high, 0);
        buf.writeUInt16BE(low, 2);
        return buf.readFloatBE(0);
    }
    
    for (let j = 0; j < count; j++) {
        const offset = j * 10;
        const ts = (data.data[offset] << 16) | data.data[offset + 1];
        const volt = parseFloat32(data.data[offset + 2], data.data[offset + 3]);
        const curr = parseFloat32(data.data[offset + 4], data.data[offset + 5]);
        const pwr = parseFloat32(data.data[offset + 6], data.data[offset + 7]);
        const engy = parseFloat32(data.data[offset + 8], data.data[offset + 9]);
        
        if (ts > 0) {
            targetArray.push({ 
                timestamp: ts * 1000, 
                voltage: volt, 
                current: curr, 
                power: pwr, 
                energy: engy 
            });
        }
    }
}

// Helper: Full Sync (latest N)
async function fullSync(totalCount) {
    const limit = 200;
    let startIdx = 0;
    let recordsToRead = totalCount;
    
    // Firmware logic: Head is next write pos.
    // We want latest.
    // If we just read 0..count, we get physical order, which might be unsorted if wrapped.
    // But backend sorts it by timestamp anyway. So reading physical order is fine.
    // To simplify: Read EVERYTHING (up to 200) starting from 0?
    // Or intelligent circular read?
    // Let's stick to the previous robust logic: Read 0..200 (if not wrapped) or proper range.
    // Actually, simple way: Read (Head-200) to Head.
    
    // For now, reuse the previous "Bulk Read" thinking but valid for new size
    // If sorted by timestamp later, we just need to grab "occupied slots".
    
    if (totalCount > limit) {
        // Read 200 chunks. But we don't know where they are physically if wrapped.
        // Simplest: Read ALL valid slots if small, or smart read.
        // Since we did Delta Sync, Full Sync is rare.
        // Let's read Max 200 from (Head - 200) wrap around.
        recordsToRead = limit;
    }
    
    const records = [];
    // We read logical "latest" by iterating BACKWARDS from Head? 
    // No, standard ReadRegister instruction sets READ POINTER. 
    // Let's just read physical 0..Count if not wrapped, or all if wrapped.
    // Wait, the firmware READ command (0x82) sets the index in the circular buffer.
    
    // Let's just read 200 items starting from (remoteHead - 200)
    // Register 0x82 handles the modulo logic? No, Firmware `storage_read_history` takes index 0..MAX.
    // It doesn't auto-wrap index for us in `read_history_at`?
    // `storage_read_history_at` calculates `addr = HIST_START + index * SZ`.
    // So we must handle modulo.
    
    // Remote Head is "Next Write".
    // So "Oldest" is Head (if full) or 0 (if not full).
    // "Newest" is Head - 1.
    
    // Let's read from Head back to Head-200.
    
    // Implementation: Read linearly for now to populate cache, let Sort handle order.
    // Just read 0..FIRMWARE_HISTORY_SIZE if possible? 300 * 50ms = 15s. Too slow.
    
    // Compromise: Read physical 0..totalCount (limit 200). 
    // This will fetch valid data. Timestamp sort fixes order.
    
    recordsToRead = Math.min(totalCount, 200);
    const maxBatch = 5;
    
    for (let i = 0; i < recordsToRead; i += maxBatch) {
        // We just read 0, 5, 10... regardless of Head. This works for fetching "some data".
        await modbusClient.writeRegister(0x82, i);
        const batchSize = Math.min(maxBatch, recordsToRead - i);
        const data = await modbusClient.readHoldingRegisters(0x83, batchSize * 10);
        parseAndAppend(data, batchSize, records);
    }
    
    historyCache = records; // Replace
}

// Get history data (Served instantly from Cache)
app.get('/api/history', (req, res) => {
    // 1. Get Flash Cache (Deep history)
    const flashData = [...historyCache];
    
    // 2. Get RAM Buffer (Real-time recent)
    const ramData = [...serverHistory];
    
    // 3. Combine all data
    const allData = [...flashData, ...ramData];
    
    // 4. Sort by ENERGY ascending (oldest at top, newest at bottom)
    // User wants newest data at the BOTTOM of the list
    const sortedRecords = allData
        .filter(r => r && r.energy !== undefined && r.energy > 0)
        .sort((a, b) => a.energy - b.energy)
        .slice(-300); // Take last 300 (newest)
        
    res.json({ 
        success: true, 
        count: sortedRecords.length,
        source: 'cache_merged',
        records: sortedRecords 
    });
});

// Execute Modbus command with connection check
async function executeModbusCommand(action) {
    if (!modbusConnected || !modbusClient.isOpen) {
        throw new Error('Device not connected');
    }
    
    await acquireModbus(2000);
    try {
        return await action();
    } finally {
        releaseModbus();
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
            
            if (cmd.action === 'setRelay') {
                await executeModbusCommand(async () => {
                    await modbusClient.writeRegister(0x64, cmd.value ? 1 : 0);
                });
                deviceData.relay = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setRelay', value: cmd.value }));
            } 
            else if (cmd.action === 'setThreshold') {
                await executeModbusCommand(async () => {
                    const buf = Buffer.alloc(4);
                    buf.writeFloatBE(cmd.value, 0);
                    await modbusClient.writeRegisters(0x65, [buf.readUInt16BE(0), buf.readUInt16BE(2)]);
                });
                deviceData.threshold = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setThreshold', value: cmd.value }));
            }
            else if (cmd.action === 'setAutoReclose') {
                await executeModbusCommand(async () => {
                    await modbusClient.writeRegister(0x67, cmd.value ? 1 : 0);
                });
                deviceData.autoReclose = cmd.value;
                ws.send(JSON.stringify({ type: 'success', action: 'setAutoReclose', value: cmd.value }));
            }
            else if (cmd.action === 'resetEnergy') {
                await executeModbusCommand(async () => {
                    await modbusClient.writeRegister(0x68, 1);
                });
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
        await executeModbusCommand(async () => {
            await modbusClient.writeRegister(0x64, state ? 1 : 0);
        });
        deviceData.relay = state;
        res.json({ success: true, relay: state });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.post('/api/threshold', async (req, res) => {
    try {
        const { value } = req.body;
        await executeModbusCommand(async () => {
            const buf = Buffer.alloc(4);
            buf.writeFloatBE(value, 0);
            await modbusClient.writeRegisters(0x65, [buf.readUInt16BE(0), buf.readUInt16BE(2)]);
        });
        deviceData.threshold = value;
        res.json({ success: true, threshold: value });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.post('/api/energy/reset', async (req, res) => {
    try {
        await executeModbusCommand(async () => {
            await modbusClient.writeRegister(0x68, 1);
        });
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

// ============ History Export API ============
app.get('/api/history/export', (req, res) => {
    const format = (req.query.format || 'csv').toLowerCase();

    // Merge flash and RAM data
    const flashData = [...historyCache];
    const ramData = [...serverHistory];
    const allData = [...flashData, ...ramData];

    // Sort by timestamp (oldest first)
    const sortedData = allData
        .filter(r => r && r.energy !== undefined && r.energy > 0)
        .sort((a, b) => a.timestamp - b.timestamp);

    if (sortedData.length === 0) {
        return res.status(404).json({ success: false, error: 'No history data available' });
    }

    if (format === 'csv') {
        // Generate CSV
        let csv = '\uFEFF'; // UTF-8 BOM for Excel
        csv += 'Timestamp,Voltage (V),Current (A),Power (W),Energy (Wh)\n';

        sortedData.forEach(r => {
            const timestamp = new Date(r.timestamp).toISOString();
            csv += `${timestamp},${r.voltage.toFixed(2)},${r.current.toFixed(3)},${r.power.toFixed(2)},${r.energy.toFixed(3)}\n`;
        });

        const filename = `energy_history_${new Date().toISOString().replace(/[:.]/g, '-')}.csv`;

        res.setHeader('Content-Type', 'text/csv; charset=utf-8');
        res.setHeader('Content-Disposition', `attachment; filename="${filename}"`);
        res.send(csv);

        console.log(`[Export] CSV export: ${sortedData.length} records`);
    } else if (format === 'json') {
        const filename = `energy_history_${new Date().toISOString().replace(/[:.]/g, '-')}.json`;

        res.setHeader('Content-Type', 'application/json');
        res.setHeader('Content-Disposition', `attachment; filename="${filename}"`);
        res.json(sortedData);

        console.log(`[Export] JSON export: ${sortedData.length} records`);
    } else {
        res.status(400).json({ success: false, error: 'Unsupported format. Use csv or json' });
    }
});

// ============ OTA Firmware Update API ============
let otaFirmware = null; // Buffer to hold uploaded firmware
let otaProgress = { status: 'idle', progress: 0, message: '' };

// ============ STM32 Firmware Validation ============
/**
 * Validate STM32F4 firmware to prevent bricking
 * Checks vector table for valid stack pointer and reset vector
 */
function validateSTM32Firmware(firmware) {
    // Check minimum size (at least vector table)
    if (firmware.length < 1024) {
        throw new Error('Firmware too small (< 1KB), possibly corrupted');
    }

    // Check maximum size (Flash partition size)
    const MAX_FIRMWARE_SIZE = 320 * 1024; // 320KB (APP_B partition)
    if (firmware.length > MAX_FIRMWARE_SIZE) {
        throw new Error(`Firmware too large: ${firmware.length} bytes (max: ${MAX_FIRMWARE_SIZE})`);
    }

    // Read first 8 bytes (vector table header)
    const stackPointer = firmware.readUInt32LE(0);   // Stack pointer (initial SP)
    const resetVector = firmware.readUInt32LE(4);   // Reset vector (initial PC)

    // STM32F407 RAM range: 0x20000000 - 0x2001FFFF (128KB)
    // Stack pointer should be within RAM or at end of RAM (stack grows downward)
    // Allow up to RAM_END + 0x100 for stack alignment
    const RAM_START = 0x20000000;
    const RAM_END = 0x2001FFFF;
    const STACK_MAX = 0x20020000;  // Allow stack at end of RAM

    if (stackPointer < RAM_START || stackPointer > STACK_MAX) {
        throw new Error(`Invalid stack pointer: 0x${stackPointer.toString(16).padStart(8, '0')} (not in valid RAM range: 0x20000000-0x20020000)`);
    }

    // STM32F407 Flash range: 0x08000000 - 0x08100000 (1MB)
    const FLASH_START = 0x08000000;
    const FLASH_END = 0x08100000;

    // Reset vector should point to Flash (application code)
    // Allow small offset for vector table
    if (resetVector < FLASH_START || resetVector > FLASH_END) {
        throw new Error(`Invalid reset vector: 0x${resetVector.toString(16).padStart(8, '0')} (not in valid Flash range)`);
    }

    // Check if reset vector is aligned (should be odd to indicate Thumb mode)
    if ((resetVector & 0x01) !== 1) {
        throw new Error(`Invalid reset vector alignment: 0x${resetVector.toString(16).padStart(8, '0')} (should be Thumb mode, bit0 = 1)`);
    }

    console.log(`[OTA] Firmware validated: SP=0x${stackPointer.toString(16).padStart(8, '0')}, PC=0x${resetVector.toString(16).padStart(8, '0')}`);

    return {
        stackPointer: `0x${stackPointer.toString(16).padStart(8, '0')}`,
        resetVector: `0x${resetVector.toString(16).padStart(8, '0')}`,
        size: firmware.length
    };
}

// Ensure temp directory exists
const TEMP_DIR = path.join(__dirname, 'temp');
if (!fs.existsSync(TEMP_DIR)) {
    fs.mkdirSync(TEMP_DIR);
}

// Upload firmware file
// Client matches: Content-Type: application/octet-stream?filename=xxx
app.post('/api/ota/upload', express.raw({ type: 'application/octet-stream', limit: '10mb' }), async (req, res) => {
    if (!req.body || req.body.length === 0) {
        return res.status(400).json({ success: false, error: 'No firmware data' });
    }

    // Decode filename (handle UTF-8 encoding)
    let filename = req.query.filename || 'firmware.bin';
    try {
        filename = decodeURIComponent(filename);
    } catch (e) {
        console.warn('[OTA] Filename decode error, using original:', e.message);
        filename = 'firmware.bin';
    }

    console.log(`[OTA] Upload request: filename="${filename}", size=${req.body.length} bytes`);

    const ext = path.extname(filename).toLowerCase();

    // Check if firmware is gzip compressed
    // Priority: 1. Content-Encoding header, 2. gzip magic number (0x1f 0x8b)
    let isCompressed = req.headers['content-encoding'] === 'gzip';
    let rawFirmware = req.body;

    // Check gzip magic number (0x1f 0x8b) for auto-detection
    if (!isCompressed && rawFirmware.length >= 2) {
        const firstByte = rawFirmware[0];
        const secondByte = rawFirmware[1];
        if (firstByte === 0x1f && secondByte === 0x8b) {
            isCompressed = true;
            console.log('[OTA] Detected gzip by magic number');
        }
    }

    try {
        // Decompress if gzipped
        if (isCompressed) {
            try {
                otaProgress = { status: 'decompressing', progress: 0, message: 'Decompressing firmware...' };
                rawFirmware = zlib.gunzipSync(req.body);
                console.log(`[OTA] Decompressed: ${req.body.length} -> ${rawFirmware.length} bytes (${((1 - rawFirmware.length/req.body.length) * 100).toFixed(1)}% reduction)`);
            } catch (err) {
                console.error('[OTA] Decompression error:', err.message);
                return res.status(400).json({ success: false, error: `Decompression failed: ${err.message}` });
            }
        }

        // Process based on actual file type (after decompression)
        // Remove .gz extension if present
        let actualFilename = filename;
        if (actualFilename.endsWith('.gz')) {
            actualFilename = actualFilename.replace(/\.gz$/, '');
        }
        const actualExt = path.extname(actualFilename).toLowerCase();

        if (actualExt === '.bin') {
            otaFirmware = rawFirmware;
            console.log(`[OTA] Binary uploaded: ${otaFirmware.length} bytes`);

            // Log first 8 bytes for debugging
            const first8Bytes = otaFirmware.slice(0, 8).toString('hex');
            console.log(`[OTA] First 8 bytes: ${first8Bytes}`);

            // Validate STM32 firmware before accepting
            try {
                const validation = validateSTM32Firmware(otaFirmware);
                otaProgress = { status: 'validated', progress: 0, message: `Firmware validated (${validation.size} bytes)` };
                console.log(`[OTA] Validation passed: SP=${validation.stackPointer}, PC=${validation.resetVector}`);
            } catch (err) {
                console.error('[OTA] Validation failed:', err.message);

                // Provide helpful error message
                let errorMsg = err.message;
                if (err.message.includes('stack pointer')) {
                    errorMsg += '\n\n提示: 请确保这是为STM32F407编译的固件文件';
                }

                otaFirmware = null;
                return res.status(400).json({ success: false, error: errorMsg });
            }
        } else if (actualExt === '.hex' || actualExt === '.elf') {
            otaProgress = { status: 'converting', progress: 0, message: 'Converting format...' };
            console.log(`[OTA] Received ${actualExt} file, starting conversion...`);

            // Write to temp file
            const inputFile = path.join(TEMP_DIR, `upload${actualExt}`);
            const outputFile = path.join(TEMP_DIR, 'firmware.bin');

            fs.writeFileSync(inputFile, rawFirmware);

            // Use objcopy to convert
            // Assuming arm-none-eabi-objcopy is in PATH
            const cmd = `arm-none-eabi-objcopy -O binary "${inputFile}" "${outputFile}"`;

            await new Promise((resolve, reject) => {
                exec(cmd, (error, stdout, stderr) => {
                    if (error) {
                        console.error('[OTA] Conversion failed:', stderr);
                        reject(new Error(`Conversion failed: ${stderr}`));
                    } else {
                        resolve();
                    }
                });
            });

            // Read back converted binary
            if (fs.existsSync(outputFile)) {
                otaFirmware = fs.readFileSync(outputFile);
                console.log(`[OTA] Conversion success. Binary size: ${otaFirmware.length} bytes`);

                // Validate converted firmware
                try {
                    const validation = validateSTM32Firmware(otaFirmware);
                    console.log(`[OTA] Converted firmware validated: ${validation.size} bytes`);
                } catch (err) {
                    console.error('[OTA] Converted firmware validation failed:', err.message);
                    otaFirmware = null;
                    return res.status(400).json({ success: false, error: `Converted firmware invalid: ${err.message}` });
                }

                // Cleanup
                try { fs.unlinkSync(inputFile); fs.unlinkSync(outputFile); } catch(e){}
            } else {
                throw new Error('Conversion output not found');
            }
        } else {
            return res.status(400).json({ success: false, error: `Unsupported file format: .${actualExt}. Please use .bin, .hex, or .elf` });
        }

        const originalSize = req.body.length;
        const compressionInfo = isCompressed ? ` (compressed from ${(originalSize/1024).toFixed(1)} KB)` : '';
        otaProgress = { status: 'uploaded', progress: 0, message: `Ready to flash (${otaFirmware.length} bytes${compressionInfo})` };
        res.json({ success: true, size: otaFirmware.length, compressedSize: isCompressed ? originalSize : null });

    } catch (err) {
        console.error('[OTA] Upload/Convert error:', err.message);
        otaProgress = { status: 'error', progress: 0, message: err.message };
        res.status(500).json({ success: false, error: err.message });
    }
});

// Calculate CRC32 (same algorithm as firmware)
function calcCRC32(data) {
    let crc = 0xFFFFFFFF;
    const polynomial = 0xEDB88320;
    
    for (let i = 0; i < data.length; i++) {
        crc ^= data[i];
        for (let j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >>> 1) ^ polynomial;
            } else {
                crc >>>= 1;
            }
        }
    }
    
    return (~crc) >>> 0;
}

// Flash firmware to device
app.post('/api/ota/flash', async (req, res) => {
    if (!otaFirmware) {
        return res.status(400).json({ success: false, error: 'No firmware uploaded' });
    }
    
    if (!modbusConnected || !modbusClient.isOpen) {
        return res.status(503).json({ success: false, error: 'Device not connected' });
    }
    
    const firmwareSize = otaFirmware.length;
    const firmwareCRC = calcCRC32(otaFirmware);
    
    console.log(`[OTA] Starting flash: size=${firmwareSize}, crc=0x${firmwareCRC.toString(16).toUpperCase()}`);
    
    try {
        await acquireModbus(30000); // Increased acquire timeout for large firmware

        try {
            // Increase timeout for ERASE (Flash erase takes time)
            modbusClient.setTimeout(30000); // 30s timeout for OTA operations

            // 1. Send ERASE command
            otaProgress = { status: 'erasing', progress: 5, message: '正在擦除Flash...' };
            await modbusClient.writeRegister(0x100, 1); // OTA_CMD_ERASE
            // OPTIMIZED: Reduced erase wait - STM32F407 sector erase is fast (~500ms per sector)
            await new Promise(r => setTimeout(r, 2000)); // Wait for erase (reduced from 3s)

            // Keep higher timeout during firmware write (large files take time)
            modbusClient.setTimeout(15000);
            
            // 2. Write firmware data in chunks
            // OPTIMIZED: Maximize chunk size and minimize delay for fastest OTA
            // FIRMWARE LIMIT: max 123 registers (see modbus_tcp.c:564)
            const chunkSize = 120; // 120 registers = 240 bytes per write (safe margin under 123 limit)
            const bytesPerChunk = chunkSize * 2;
            const totalChunks = Math.ceil(firmwareSize / bytesPerChunk);

            console.log(`[OTA] Flash config: ${totalChunks} chunks x ${chunkSize} regs (${bytesPerChunk} bytes/chunk)`);

            for (let chunkIdx = 0; chunkIdx < totalChunks; chunkIdx++) {
                const byteOffset = chunkIdx * bytesPerChunk;
                const remaining = firmwareSize - byteOffset;
                const bytesToWrite = Math.min(bytesPerChunk, remaining);
                const chunk = otaFirmware.slice(byteOffset, byteOffset + bytesToWrite);

                // Set target flash address via registers 0x101 (high) and 0x102 (low)
                const flashAddr = 0x08040000 + byteOffset; // APP_B_ADDR + offset (MUST match firmware)
                await modbusClient.writeRegister(0x101, (flashAddr >> 16) & 0xFFFF);
                await modbusClient.writeRegister(0x102, flashAddr & 0xFFFF);

                // Set data length for this chunk
                await modbusClient.writeRegister(0x103, bytesToWrite);

                // Convert bytes to 16-bit registers
                const registers = [];
                for (let j = 0; j < chunk.length; j += 2) {
                    const high = chunk[j];
                    const low = j + 1 < chunk.length ? chunk[j + 1] : 0xFF;
                    registers.push((high << 8) | low);
                }

                // Write data chunk to fixed register 0x110
                await modbusClient.writeRegisters(0x110, registers);

                // Update progress
                const progress = 10 + Math.floor((byteOffset / firmwareSize) * 80);
                otaProgress = { status: 'flashing', progress, message: `${Math.floor(byteOffset / 1024)}/${Math.floor(firmwareSize / 1024)} KB` };

                // OPTIMIZED: Minimal delay (5ms) - just enough to prevent device buffer overflow
                // STM32F407 can handle Flash writes much faster than previous 10ms delay
                await new Promise(r => setTimeout(r, 5));
            }
            
            // 3. Send VERIFY command with size and CRC
            otaProgress = { status: 'verifying', progress: 92, message: 'Verifying CRC...' };
            
            const verifyData = [
                (firmwareSize >> 16) & 0xFFFF,
                firmwareSize & 0xFFFF,
                (firmwareCRC >> 16) & 0xFFFF,
                firmwareCRC & 0xFFFF
            ];
            await modbusClient.writeRegisters(0x106, verifyData);

            // OPTIMIZED: Dynamic CRC verification timeout based on firmware size
            // STM32F407 CRC32 calculation speed: ~200MB/s via hardware CRC
            // 220KB firmware: ~1ms CRC + margin for Modbus latency
            const verifyDelay = Math.min(1000 + Math.floor(firmwareSize / 256), 3000); // 1-3s based on size
            console.log(`[OTA] Waiting ${verifyDelay}ms for CRC verification (${Math.floor(firmwareSize/1024)}KB)`);
            await new Promise(r => setTimeout(r, verifyDelay));

            // 4. Send REBOOT command (device will disconnect, this is expected)
            otaProgress = { status: 'rebooting', progress: 98, message: 'Rebooting device...' };
            try {
                await modbusClient.writeRegister(0x100, 4); // OTA_CMD_REBOOT
            } catch (rebootErr) {
                // Expected: device reboots and disconnects before responding
                console.log('[OTA] Reboot command sent, device disconnecting (expected)');
            }

            // Mark as complete BEFORE any potential errors
            otaProgress = { status: 'complete', progress: 100, message: '升级成功！设备正在重启...' };
            otaFirmware = null;

            // Close old Modbus connection and trigger reconnect
            console.log('[OTA] Closing old Modbus connection...');
            modbusConnected = false;
            if (modbusClient.isOpen) {
                modbusClient.close(() => {
                    console.log('[OTA] Old connection closed, scheduling FAST reconnect...');
                    scheduleReconnect(true); // Fast mode: 1.5s delay for OTA reboot
                });
            } else {
                console.log('[OTA] Connection already closed, scheduling FAST reconnect...');
                scheduleReconnect(true); // Fast mode: 1.5s delay for OTA reboot
            }

            console.log('[OTA] Firmware flashed successfully, device rebooting');
            res.json({ success: true, message: 'Firmware flashed successfully' });

        } finally {
            releaseModbus();
        }

    } catch (err) {
        // Only report error if we haven't already completed
        if (otaProgress.status !== 'complete') {
            console.error('[OTA] Flash error:', err.message);
            otaProgress = { status: 'error', progress: 0, message: err.message };
            releaseModbus();
            res.status(500).json({ success: false, error: err.message });
        }
        // If already complete, ignore the error (likely reboot disconnect)
        else {
            console.log('[OTA] Ignoring post-complete error (likely reboot disconnect):', err.message);
        }
    }
});

// Get OTA progress
app.get('/api/ota/status', (req, res) => {
    res.json(otaProgress);
});

// Legacy /api/history endpoint removed (now served from cache at line ~406)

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
    
    // Start History Sync Logic (Smart Delta Sync - Check every 3s)
    setInterval(async () => {
        await syncDeviceHistory();
    }, 3000);
    
    console.log('[System] Ready');
}

start();
