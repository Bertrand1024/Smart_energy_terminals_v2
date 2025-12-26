/**
 * Smart Energy Terminal - Configuration
 */

module.exports = {
    // ============ Web Server ============
    web: {
        port: process.env.WEB_PORT || 3000,
        host: process.env.WEB_HOST || '0.0.0.0'
    },

    // ============ Modbus Device ============
    device: {
        ip: process.env.DEVICE_IP || '192.168.1.30',
        port: parseInt(process.env.DEVICE_PORT) || 502,
        unitId: parseInt(process.env.DEVICE_UNIT_ID) || 1,
        timeout: parseInt(process.env.DEVICE_TIMEOUT) || 5000,
        reconnectDelay: parseInt(process.env.DEVICE_RECONNECT_DELAY) || 5000
    },

    // ============ Polling & Sync ============
    polling: {
        interval: parseInt(process.env.POLLING_INTERVAL) || 1000,    // Data poll interval
        historySync: parseInt(process.env.HISTORY_SYNC) || 3000     // History sync interval
    },

    // ============ History Buffers ============
    history: {
        serverMax: parseInt(process.env.SERVER_HISTORY_MAX) || 100,    // RAM buffer
        firmwareMax: parseInt(process.env.FIRMWARE_HISTORY_MAX) || 300, // Flash buffer
        deltaSyncThreshold: parseInt(process.env.DELTA_SYNC_THRESHOLD) || 100
    },

    // ============ OTA Settings ============
    ota: {
        maxFileSize: 10 * 1024 * 1024,  // 10MB
        tempDir: './temp',
        flashAddr: 0x08040000,          // APP_B_ADDR
        chunkSize: 64,                  // Registers per write
        chunkDelay: 30,                 // ms between chunks
        eraseTimeout: 20000,            // ms
        verifyTimeout: 2000             // ms
    },

    // ============ Logging ============
    logging: {
        level: process.env.LOG_LEVEL || 'info',  // 'debug' | 'info' | 'warn' | 'error'
        modbus: process.env.LOG_MODBUS === 'true'  // Detailed Modbus logs
    }
};
