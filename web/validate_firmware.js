const fs = require('fs');
const path = require('path');

const firmwarePath = path.join(__dirname, 'build', 'SmartEnergy_Monitor.bin');

console.log('=== STM32F407 固件验证工具 ===\n');

if (fs.existsSync(firmwarePath)) {
    const firmware = fs.readFileSync(firmwarePath);

    console.log('✅ 找到固件文件');
    console.log('📁 文件路径:', firmwarePath);
    console.log('📏 文件大小:', firmware.length, 'bytes (' + (firmware.length / 1024).toFixed(1) + ' KB)\n');

    // 检查最小/最大尺寸
    if (firmware.length < 1024) {
        console.log('❌ 固件太小 (< 1KB)');
        return;
    }

    if (firmware.length > 320 * 1024) {
        console.log('❌ 固件太大 (> 320KB)');
        return;
    }

    console.log('✅ 文件大小检查通过\n');

    // 读取向量表
    const stackPointer = firmware.readUInt32LE(0);
    const resetVector = firmware.readUInt32LE(4);

    console.log('📊 向量表分析:');
    console.log('   前8字节 (hex):', firmware.slice(0, 8).toString('hex'));
    console.log('   栈指针 (SP):    0x' + stackPointer.toString(16).padStart(8, '0').toUpperCase());
    console.log('   复位向量 (PC):  0x' + resetVector.toString(16).padStart(8, '0').toUpperCase());
    console.log();

    // 验证栈指针
    const RAM_START = 0x20000000;
    const RAM_END = 0x2001FFFF;
    const STACK_MAX = 0x20020000;

    console.log('🔍 栈指针验证:');
    console.log('   有效范围: 0x' + RAM_START.toString(16).toUpperCase() + ' - 0x' + STACK_MAX.toString(16).toUpperCase());
    console.log('   RAM范围:   0x' + RAM_START.toString(16).toUpperCase() + ' - 0x' + RAM_END.toString(16).toUpperCase());
    console.log('   栈顶允许:  0x' + STACK_MAX.toString(16).toUpperCase());

    if (stackPointer >= RAM_START && stackPointer <= STACK_MAX) {
        console.log('   ✅ 栈指针有效');
        if (stackPointer === STACK_MAX) {
            console.log('   ℹ️  栈指针指向栈顶 (正常)');
        }
    } else {
        console.log('   ❌ 栈指针无效!');
        return;
    }
    console.log();

    // 验证复位向量
    const FLASH_START = 0x08000000;
    const FLASH_END = 0x08100000;

    console.log('🔍 复位向量验证:');
    console.log('   有效范围: 0x' + FLASH_START.toString(16).toUpperCase() + ' - 0x' + FLASH_END.toString(16).toUpperCase());

    if (resetVector >= FLASH_START && resetVector <= FLASH_END) {
        console.log('   ✅ 复位向量在Flash范围内');
    } else {
        console.log('   ❌ 复位向量无效!');
        return;
    }

    // 检查Thumb模式
    if ((resetVector & 0x01) === 1) {
        console.log('   ✅ Thumb模式 (bit0 = 1)');
    } else {
        console.log('   ❌ 非Thumb模式!');
        return;
    }
    console.log();

    console.log('━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━');
    console.log('✅ 固件验证通过！可以安全上传。');
    console.log('━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━');

} else {
    console.log('❌ 找不到固件文件:', firmwarePath);
    console.log('\n请先编译固件:');
    console.log('  cd build');
    console.log('  ninja');
}
