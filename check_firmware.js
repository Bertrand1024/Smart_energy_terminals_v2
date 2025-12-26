const fs = require('fs');
const path = require('path');

const firmwarePath = path.join(__dirname, 'build', 'SmartEnergy_Monitor.bin');

if (fs.existsSync(firmwarePath)) {
    const firmware = fs.readFileSync(firmwarePath);

    console.log('Firmware size:', firmware.length, 'bytes');
    console.log('\nFirst 16 bytes (hex):');
    console.log(firmware.slice(0, 16).toString('hex'));

    // Read vector table
    const stackPointer = firmware.readUInt32LE(0);
    const resetVector = firmware.readUInt32LE(4);

    console.log('\nVector Table:');
    console.log('Stack Pointer (SP): 0x' + stackPointer.toString(16).padStart(8, '0').toUpperCase());
    console.log('Reset Vector (PC):  0x' + resetVector.toString(16).padStart(8, '0').toUpperCase());

    // Validate
    console.log('\nValidation:');
    console.log('Stack pointer valid?', stackPointer >= 0x20000000 && stackPointer <= 0x20020000);
    console.log('Reset vector valid?', resetVector >= 0x08000000 && resetVector <= 0x08100000);
    console.log('Thumb mode?', (resetVector & 0x01) === 1);
} else {
    console.log('Firmware file not found:', firmwarePath);
}
