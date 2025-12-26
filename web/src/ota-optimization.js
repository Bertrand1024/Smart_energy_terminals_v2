/**
 * OTA Performance Optimizations
 * 性能优化建议
 */

// ============ 1. 增量升级 (差分升级) ============

/*
当前问题: 每次都传输完整固件(~220KB)
优化方案: 只传输变化的部分

实现思路:
1. 服务器计算新旧固件的差异(bsdiff算法)
2. 只传输差分补丁文件
3. 设备端应用补丁

预期效果: 固件大小减少70-90%
*/

const bsdiff = require('bsdiff');

// 生成差分补丁
async function generatePatch(oldFirmware, newFirmware) {
    const patch = await bsdiff.binary(oldFirmware, newFirmware);
    console.log(`[OTA] Patch size: ${patch.length} bytes (${(patch.length/newFirmware.length*100).toFixed(1)}%)`);
    return patch;
}

// 应用补丁 (设备端实现，这里仅作说明)
/*
// STM32设备端代码思路
void apply_patch(const uint8_t* old_fw, const uint8_t* patch, uint8_t* new_fw) {
    // 使用bspatch库
    bspatch(old_fw, patch, new_fw, old_size, patch_size, new_size);
}
*/

// ============ 2. 压缩传输 ============

const zlib = require('zlib');

function compressFirmware(firmware) {
    // 使用gzip压缩
    const compressed = zlib.gzipSync(firmware);
    const ratio = ((1 - compressed.length / firmware.length) * 100).toFixed(1);

    console.log(`[OTA] Compression: ${firmware.length} -> ${compressed.length} bytes (${ratio}% reduction)`);

    return compressed;
}

function decompressFirmware(compressed) {
    return zlib.gunzipSync(compressed);
}

// API端点示例:
/*
app.post('/api/ota/upload/compressed', express.raw({ type: 'application/octet-stream', limit: '10mb' }), async (req, res) => {
    try {
        // 1. 解压缩
        const firmware = decompressFirmware(req.body);

        // 2. 验证
        if (!validateFirmware(firmware)) {
            return res.status(400).json({ success: false, error: 'Invalid firmware' });
        }

        // 3. 继续正常OTA流程
        otaFirmware = firmware;
        res.json({ success: true, size: firmware.length, compressedSize: req.body.length });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});
*/

// ============ 3. 并行写入优化 ============

/*
当前: 串行写入Modbus寄存器，64寄存器/次，30ms延迟
优化: 增加块大小，减少延迟
*/

async function flashOptimized(modbusClient, firmware, config) {
    const {
        chunkSize = 128,        // 增大到128寄存器(256字节)
        chunkDelay = 10,         // 减少延迟到10ms
        flashAddr = 0x08040000
    } = config;

    const bytesPerChunk = chunkSize * 2;
    const totalChunks = Math.ceil(firmware.length / bytesPerChunk);

    console.log(`[OTA] Optimized flash: ${totalChunks} chunks, ${chunkSize} regs/chunk`);

    for (let i = 0; i < totalChunks; i++) {
        const byteOffset = i * bytesPerChunk;
        const chunk = firmware.slice(byteOffset, byteOffset + bytesPerChunk);

        // 设置Flash地址
        const addr = flashAddr + byteOffset;
        await modbusClient.writeRegister(0x101, (addr >> 16) & 0xFFFF);
        await modbusClient.writeRegister(0x102, addr & 0xFFFF);
        await modbusClient.writeRegister(0x103, chunk.length);

        // 转换字节为寄存器
        const registers = [];
        for (let j = 0; j < chunk.length; j += 2) {
            const high = chunk[j];
            const low = chunk[j + 1] || 0xFF;
            registers.push((high << 8) | low);
        }

        // 写入
        await modbusClient.writeRegisters(0x110, registers);

        // 进度回调
        const progress = Math.floor((byteOffset / firmware.length) * 100);
        onProgress(progress);

        // 减少延迟
        if (chunkDelay > 0) {
            await new Promise(r => setTimeout(r, chunkDelay));
        }
    }
}

// 性能对比:
/*
当前方案:
- 64寄存器/次
- 30ms延迟
- 总时间: ~220KB / 128B * 30ms ≈ 52秒

优化方案:
- 128寄存器/次
- 10ms延迟
- 总时间: ~220KB / 256B * 10ms ≈ 9秒
提速: 5.8倍!
*/

// ============ 4. 断点续传 ============

class OTADownloadManager {
    constructor() {
        this.downloads = new Map(); // sessionId -> { firmware, offset, chunks }
    }

    startDownload(sessionId, firmwareSize) {
        this.downloads.set(sessionId, {
            firmwareSize,
            receivedChunks: [],
            lastChunkIndex: -1
        });
    }

    addChunk(sessionId, chunkIndex, data) {
        const session = this.downloads.get(sessionId);
        if (!session) throw new Error('Invalid session');

        session.receivedChunks[chunkIndex] = data;
        session.lastChunkIndex = chunkIndex;

        // 返回进度
        const received = session.receivedChunks.filter(Boolean).length;
        const total = Math.ceil(session.firmwareSize / CHUNK_SIZE);
        return Math.floor((received / total) * 100);
    }

    completeDownload(sessionId) {
        const session = this.downloads.get(sessionId);
        if (!session) throw new Error('Invalid session');

        // 合并所有分块
        const firmware = Buffer.concat(session.receivedChunks.filter(Boolean));
        this.downloads.delete(sessionId);

        return firmware;
    }

    // 断点续传: 客户端询问上次传输位置
    getLastChunkIndex(sessionId) {
        const session = this.downloads.get(sessionId);
        return session ? session.lastChunkIndex : -1;
    }
}

const otaManager = new OTADownloadManager();

// API示例:
/*
app.post('/api/ota/upload/chunk', (req, res) => {
    const { sessionId, chunkIndex, data } = req.body;

    try {
        const progress = otaManager.addChunk(sessionId, chunkIndex, Buffer.from(data, 'base64'));
        res.json({ success: true, progress });
    } catch (err) {
        res.status(500).json({ success: false, error: err.message });
    }
});

app.get('/api/ota/resume/:sessionId', (req, res) => {
    const lastChunk = otaManager.getLastChunkIndex(req.params.sessionId);
    res.json({ success: true, lastChunk });
});
*/

module.exports = {
    generatePatch,
    compressFirmware,
    decompressFirmware,
    flashOptimized,
    OTADownloadManager
};
