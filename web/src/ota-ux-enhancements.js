/**
 * OTA UX Enhancements
 * 用户体验改进建议
 */

// ============ 1. 固件信息提取 ============

function extractFirmwareMetadata(firmware) {
    // 从ELF/HEX文件中提取版本信息
    const metadata = {
        version: 'unknown',
        buildDate: 'unknown',
        gitCommit: 'unknown',
        description: 'unknown'
    };

    // 方法1: 搜索固件中的版本字符串
    const firmwareStr = firmware.toString('utf8', 0, Math.min(firmware.length, 1024 * 100));

    // 查找常见版本模式
    const versionPatterns = [
        /VERSION\s*:\s*([\d.]+)/i,
        /Firmware Version\s*:\s*([\d.]+)/i,
        /v(\d+\.\d+\.\d+)/,
    ];

    for (const pattern of versionPatterns) {
        const match = firmwareStr.match(pattern);
        if (match) {
            metadata.version = match[1];
            break;
        }
    }

    // 查找构建日期
    const dateMatch = firmwareStr.match(/Build Date\s*:\s*(.+)/i);
    if (dateMatch) {
        metadata.buildDate = dateMatch[1];
    }

    // 查找Git提交哈希
    const gitMatch = firmwareStr.match(/Git Commit\s*:\s*([a-f0-9]+)/i);
    if (gitMatch) {
        metadata.gitCommit = gitMatch[1];
    }

    // 方法2: 从文件名提取
    const filenamePatterns = [
        /(\d+\.\d+\.\d+)\.bin/,
        /firmware[_-]?v?(\d[\d.]*)/i,
    ];

    return metadata;
}

// 使用示例:
/*
app.post('/api/ota/upload', ..., async (req, res) => {
    const firmware = req.body;

    // 提取元数据
    const metadata = extractFirmwareMetadata(firmware);

    console.log('[OTA] Firmware info:', metadata);

    res.json({
        success: true,
        size: firmware.length,
        metadata
    });
});
*/

// ============ 2. 升级前预检查 ============

async function preUpgradeCheck(deviceIP) {
    const checks = {
        network: false,
        power: false,
        storage: false,
        version: false
    };

    try {
        // 1. 网络稳定性检查
        const pingResult = await ping(deviceIP, { count: 5 });
        checks.network = pingResult.alive && pingResult.packetLoss < 20;

        // 2. 设备电源状态 (通过Modbus读取)
        const vdd = await readDeviceVDD(deviceIP);
        checks.power = vdd > 2.7; // PVD阈值之上

        // 3. Flash存储空间
        const freeFlash = await readDeviceFreeFlash(deviceIP);
        checks.storage = freeFlash > 256 * 1024; // 至少256KB

        // 4. 当前版本
        const currentVersion = await readDeviceVersion(deviceIP);
        checks.version = currentVersion !== null;

    } catch (err) {
        console.error('[OTA] Pre-check error:', err.message);
    }

    return {
        ready: Object.values(checks).every(v => v),
        checks
    };
}

// API端点:
/*
app.get('/api/ota/precheck', async (req, res) => {
    const check = await preUpgradeCheck(CONFIG.deviceIP);

    if (!check.ready) {
        return res.json({
            ready: false,
            warnings: Object.entries(check.checks)
                .filter(([k, v]) => !v)
                .map(([k]) => k)
        });
    }

    res.json({ ready: true });
});
*/

// ============ 3. 滚动升级 (多设备) ============

class RollingUpgradeManager {
    constructor() {
        this.devices = [];
        this.batchSize = 3; // 每批升级3个设备
        this.batchDelay = 60000; // 批次间延迟60秒
    }

    async startRollingUpgrade(deviceList, firmware) {
        this.devices = deviceList.map(id => ({
            id,
            status: 'pending',
            startTime: null,
            endTime: null,
            error: null
        }));

        const results = [];

        // 分批升级
        for (let i = 0; i < deviceList.length; i += this.batchSize) {
            const batch = deviceList.slice(i, i + this.batchSize);

            // 并行升级当前批次
            const batchPromises = batch.map(deviceId =>
                this.upgradeDevice(deviceId, firmware)
            );

            const batchResults = await Promise.allSettled(batchPromises);
            results.push(...batchResults);

            // 等待确认设备正常后再继续
            await this.verifyBatch(batch);
        }

        return results;
    }

    async upgradeDevice(deviceId, firmware) {
        const device = this.devices.find(d => d.id === deviceId);
        device.status = 'upgrading';
        device.startTime = Date.now();

        try {
            await this.flashFirmware(deviceId, firmware);
            await this.verifyUpgrade(deviceId);

            device.status = 'success';
            device.endTime = Date.now();
        } catch (err) {
            device.status = 'failed';
            device.error = err.message;
            device.endTime = Date.now();
        }
    }

    async verifyBatch(deviceIds) {
        // 验证设备是否在线且响应正常
        for (const id of deviceIds) {
            try {
                await ping(id);
                // 读取版本号确认升级成功
                const version = await readDeviceVersion(id);
                console.log(`[Rolling Upgrade] ${id} verified, version: ${version}`);
            } catch (err) {
                console.error(`[Rolling Upgrade] ${id} verification failed:`, err.message);
            }
        }

        // 等待一段时间再继续下一批
        await new Promise(r => setTimeout(r, this.batchDelay));
    }

    getProgress() {
        const total = this.devices.length;
        const completed = this.devices.filter(d => d.status === 'success' || d.status === 'failed').length;

        return {
            total,
            completed,
            progress: Math.floor((completed / total) * 100),
            devices: this.devices
        };
    }
}

// API端点:
/*
const rollingManager = new RollingUpgradeManager();

app.post('/api/ota/rolling', async (req, res) => {
    const { deviceIds } = req.body;

    // 启动滚动升级
    rollingManager.startRollingUpgrade(deviceIds, otaFirmware);

    res.json({ success: true, message: 'Rolling upgrade started' });
});

app.get('/api/ota/rolling/progress', (req, res) => {
    res.json(rollingManager.getProgress());
});
*/

// ============ 4. 回滚机制 ============

/*
当前实现: 双分区 (App A, App B)
改进建议: 添加自动回滚触发条件
*/

// 设备端伪代码 (C语言):
/*
#define ROLLBACK_TIMEOUT_MS 30000  // 30秒内应用必须确认升级成功

void ota_application_start(void) {
    // 启动看门狗定时器
    watchdog_start(ROLLBACK_TIMEOUT_MS);

    // 初始化应用
    if (app_init() != 0) {
        // 初始化失败,触发回滚
        trigger_rollback();
    }
}

void ota_mark_successful(void) {
    // 应用运行正常,标记升级成功
    flash_write_flag(OTA_SUCCESS_FLAG);
    watchdog_stop();  // 停止看门狗
}

// 在网络连接建立后调用
void on_network_ready(void) {
    ota_mark_successful();
}
*/

// 服务器端: 检测回滚
/*
async function detectRollback(deviceIP) {
    const versionBefore = await readDeviceVersion(deviceIP);
    await flashFirmware(deviceIP, firmware);

    // 等待设备重启
    await sleep(5000);

    const versionAfter = await readDeviceVersion(deviceIP);

    // 如果版本号相同或更低,说明可能回滚了
    if (versionAfter <= versionBefore) {
        console.warn(`[OTA] Possible rollback detected: ${versionBefore} -> ${versionAfter}`);
        return true;
    }

    return false;
}
*/

// ============ 5. 升级日志记录 ============

const fs = require('fs');
const path = require('path');

class OTALogger {
    constructor(logDir = './ota_logs') {
        this.logDir = logDir;
        if (!fs.existsSync(logDir)) {
            fs.mkdirSync(logDir, { recursive: true });
        }
    }

    logUpgrade(deviceId, firmwareInfo, result) {
        const logEntry = {
            timestamp: new Date().toISOString(),
            deviceId,
            firmware: {
                version: firmwareInfo.version,
                size: firmwareInfo.size,
                crc32: firmwareInfo.crc32
            },
            result: {
                success: result.success,
                duration: result.duration,
                error: result.error
            }
        };

        const dateStr = new Date().toISOString().split('T')[0];
        const logFile = path.join(this.logDir, `ota_${dateStr}.jsonl`);

        // 追加写入日志文件 (JSONL格式)
        fs.appendFileSync(logFile, JSON.stringify(logEntry) + '\n');

        console.log('[OTA Logger] Logged upgrade:', deviceId);
    }

    getHistory(deviceId = null, days = 30) {
        const logs = [];
        const files = fs.readdirSync(this.logDir)
            .filter(f => f.endsWith('.jsonl'))
            .slice(-days); // 最近N天

        for (const file of files) {
            const content = fs.readFileSync(path.join(this.logDir, file), 'utf8');
            const lines = content.split('\n').filter(Boolean);

            for (const line of lines) {
                const entry = JSON.parse(line);
                if (!deviceId || entry.deviceId === deviceId) {
                    logs.push(entry);
                }
            }
        }

        return logs.sort((a, b) => new Date(b.timestamp) - new Date(a.timestamp));
    }
}

const otaLogger = new OTALogger();

// 使用示例:
/*
app.post('/api/ota/flash', async (req, res) => {
    const startTime = Date.now();

    try {
        // 执行升级
        await flashFirmware();

        const duration = Date.now() - startTime;

        // 记录成功日志
        otaLogger.logUpgrade(CONFIG.deviceIP, {
            version: '2.3.0',
            size: otaFirmware.length,
            crc32: calcCRC32(otaFirmware)
        }, { success: true, duration });

        res.json({ success: true });
    } catch (err) {
        const duration = Date.now() - startTime;

        // 记录失败日志
        otaLogger.logUpgrade(CONFIG.deviceIP, {
            version: '2.3.0',
            size: otaFirmware.length,
            crc32: calcCRC32(otaFirmware)
        }, { success: false, duration, error: err.message });

        res.status(500).json({ success: false, error: err.message });
    }
});

// 查询历史记录
app.get('/api/ota/history', (req, res) => {
    const { deviceId, days } = req.query;
    const history = otaLogger.getHistory(deviceId, parseInt(days) || 30);
    res.json({ history });
});
*/

module.exports = {
    extractFirmwareMetadata,
    preUpgradeCheck,
    RollingUpgradeManager,
    OTALogger
};
