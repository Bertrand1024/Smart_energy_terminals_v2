/**
 * OTA Security Enhancements
 * 建议的固件安全验证机制
 */

// ============ 1. 固件签名验证 ============

const crypto = require('crypto');

// 固件签名验证 (使用HMAC-SHA256)
function verifyFirmwareSignature(firmware, signature, publicKey) {
    try {
        // 计算固件哈希
        const hash = crypto.createHash('sha256').update(firmware).digest('hex');

        // 验证签名 (这里简化示例，实际应该使用非对称加密)
        const hmac = crypto.createHmac('sha256', publicKey);
        hmac.update(firmware);
        const calculatedSignature = hmac.digest('hex');

        if (calculatedSignature !== signature) {
            throw new Error('Firmware signature mismatch');
        }

        console.log('[OTA] Signature verified successfully');
        return true;
    } catch (err) {
        console.error('[OTA] Signature verification failed:', err.message);
        return false;
    }
}

// 使用示例:
// 在OTA上传端点中添加签名验证
/*
app.post('/api/ota/upload', upload.single('firmware'), async (req, res) => {
    const { signature, version } = req.body;
    const firmware = req.file.buffer;

    // 验证签名
    const PUBLIC_KEY = process.env.FIRMWARE_PUBLIC_KEY || 'default-key';
    if (!verifyFirmwareSignature(firmware, signature, PUBLIC_KEY)) {
        return res.status(403).json({ success: false, error: 'Invalid signature' });
    }

    // 继续正常OTA流程...
});
*/

// ============ 2. 固件版本检查 ============

function validateFirmwareVersion(newVersion, currentVersion) {
    // 语义化版本比较
    const parseVersion = (v) => v.split('.').map(Number);

    const [newMajor, newMinor, newPatch] = parseVersion(newVersion);
    const [curMajor, curMinor, curPatch] = parseVersion(currentVersion);

    // 防止降级 (可选，某些场景可能需要)
    if (newMajor < curMajor) {
        return {
            valid: false,
            reason: 'Major version downgrade not allowed'
        };
    }

    // 版本相同警告
    if (newMajor === curMajor &&
        newMinor === curMinor &&
        newPatch === curPatch) {
        return {
            valid: false,
            reason: 'Same version already installed'
        };
    }

    return { valid: true };
}

// 使用示例:
/*
const versionCheck = validateFirmwareVersion(req.body.version, '2.2.0');
if (!versionCheck.valid) {
    return res.status(400).json({ success: false, error: versionCheck.reason });
}
*/

// ============ 3. 固件大小限制 ============

const MAX_FIRMWARE_SIZE = 512 * 1024; // 512KB (实际Flash分区大小)

function validateFirmwareSize(firmware) {
    if (firmware.length > MAX_FIRMWARE_SIZE) {
        return {
            valid: false,
            reason: `Firmware too large: ${firmware.length} bytes (max: ${MAX_FIRMWARE_SIZE})`
        };
    }

    // 检查最小合理大小 (至少有向量表)
    if (firmware.length < 1024) {
        return {
            valid: false,
            reason: 'Firmware too small, possibly corrupted'
        };
    }

    return { valid: true };
}

// ============ 4. STM32 向量表验证 ============

function validateSTM32VectorTable(firmware) {
    // STM32向量表前4字节应该是栈指针(RAM顶地址)
    const stackPointer = firmware.readUInt32LE(0);

    // STM32F407的RAM地址范围: 0x20000000 - 0x2001FFFF
    const RAM_START = 0x20000000;
    const RAM_END = 0x2001FFFF;

    if (stackPointer < RAM_START || stackPointer > RAM_END) {
        return {
            valid: false,
            reason: `Invalid stack pointer: 0x${stackPointer.toString(16)}`
        };
    }

    // 第5-8字节应该是复位向量(应该指向Flash区域)
    const resetVector = firmware.readUInt32LE(4);
    const FLASH_START = 0x08000000;
    const FLASH_END = 0x08100000;

    if (resetVector < FLASH_START || resetVector > FLASH_END) {
        return {
            valid: false,
            reason: `Invalid reset vector: 0x${resetVector.toString(16)}`
        };
    }

    return { valid: true };
}

// ============ 综合验证函数 ============

function performFirmwareValidation(firmware, metadata) {
    const checks = [
        validateFirmwareSize(firmware),
        validateSTM32VectorTable(firmware),
    ];

    if (metadata.version) {
        checks.push(validateFirmwareVersion(metadata.version, metadata.currentVersion));
    }

    for (const check of checks) {
        if (!check.valid) {
            return { valid: false, reason: check.reason };
        }
    }

    return { valid: true };
}

module.exports = {
    verifyFirmwareSignature,
    validateFirmwareVersion,
    validateFirmwareSize,
    validateSTM32VectorTable,
    performFirmwareValidation
};
