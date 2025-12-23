/**
 * Smart Energy Terminal - Frontend Application
 */

// ============ Configuration ============
const WS_URL = `ws://${window.location.hostname}:${window.location.port}`;

// ============ State ============
let ws = null;
let waveData = [];
const WAVE_MAX_POINTS = 100;
let isConnected = false;

// ============ DOM Elements ============
const elements = {
    voltage: document.getElementById('voltage'),
    current: document.getElementById('current'),
    power: document.getElementById('power'),
    energy: document.getElementById('energy'),
    currentValue: document.getElementById('currentValue'),
    alarmStatus: document.getElementById('alarmStatus'),
    deviceIP: document.getElementById('deviceIP'),
    connectionStatus: document.getElementById('connectionStatus'),
    connectionText: document.getElementById('connectionText'),
    relaySwitch: document.getElementById('relaySwitch'),
    relayLabel: document.getElementById('relayLabel'),
    thresholdInput: document.getElementById('thresholdInput'),
    btnSetThreshold: document.getElementById('btnSetThreshold'),
    btnResetEnergy: document.getElementById('btnResetEnergy'),
    waveChart: document.getElementById('waveChart'),
    toast: document.getElementById('toast')
};

// ============ Toast Notification ============
function showToast(message, isError = false) {
    const messages = {
        'setRelay successful': '继电器设置成功',
        'setThreshold successful': '阈值设置成功',
        'setAutoReclose successful': '自动重合闸设置成功',
        'resetEnergy successful': '能量清零成功',
        'Not connected to server': '未连接到服务器',
        'Invalid threshold value': '阈值无效'
    };
    const displayMsg = messages[message] || message;
    elements.toast.textContent = displayMsg;
    elements.toast.className = isError ? 'toast error show' : 'toast show';
    setTimeout(() => {
        elements.toast.classList.remove('show');
    }, 2500);
}

// ============ WebSocket Connection ============
function connectWebSocket() {
    ws = new WebSocket(WS_URL);
    
    ws.onopen = () => {
        console.log('[WS] Connected');
        isConnected = true;
        elements.connectionStatus.classList.add('connected');
        elements.connectionText.textContent = '已连接';
        elements.connectionText.className = 'settings-value ok';
    };
    
    ws.onmessage = (event) => {
        try {
            const msg = JSON.parse(event.data);
            
            if (msg.type === 'data') {
                updateDisplay(msg);
            } else if (msg.type === 'success') {
                showToast(`${msg.action} successful`);
            } else if (msg.type === 'error') {
                showToast(msg.message, true);
            }
        } catch (e) {
            console.error('[WS] Parse error:', e);
        }
    };
    
    ws.onclose = () => {
        console.log('[WS] Disconnected');
        isConnected = false;
        elements.connectionStatus.classList.remove('connected');
        elements.connectionText.textContent = '连接断开';
        elements.connectionText.className = 'settings-value alarm';
        setTimeout(connectWebSocket, 3000);
    };
    
    ws.onerror = (error) => {
        console.error('[WS] Error:', error);
    };
}

// ============ Send Command ============
function sendCommand(action, value) {
    if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ action, value }));
    } else {
        showToast('Not connected to server', true);
    }
}

// ============ Display Update ============
function updateDisplay(data) {
    // Update cards
    elements.voltage.textContent = data.voltage.toFixed(2);
    elements.current.textContent = (data.current * 1000).toFixed(2);
    elements.power.textContent = (data.power * 1000).toFixed(2);
    elements.energy.textContent = data.energy.toFixed(3);
    
    // Update current value badge
    elements.currentValue.textContent = `${(data.current * 1000).toFixed(2)} mA`;
    
    // Update status
    const currentMA = data.current * 1000;
    const threshold = data.threshold || 20.0;
    
    if (currentMA > threshold) {
        elements.alarmStatus.textContent = '报警!';
        elements.alarmStatus.className = 'status-value alarm';
    } else {
        elements.alarmStatus.textContent = '无';
        elements.alarmStatus.className = 'status-value ok';
    }
    
    // Update relay display
    elements.relaySwitch.checked = data.relay;
    if (elements.relayLabel) {
        elements.relayLabel.textContent = data.relay ? '开启' : '关闭';
    }
    
    // Update threshold only on first load (don't overwrite user input)
    if (data.threshold !== undefined && !elements.thresholdInput._userEdited) {
        elements.thresholdInput.value = data.threshold.toFixed(1);
    }
    
    // Update connection status
    if (data.connected !== undefined) {
        if (data.connected) {
            elements.connectionText.textContent = '已连接';
            elements.connectionText.className = 'settings-value ok';
        } else {
            elements.connectionText.textContent = '设备离线';
            elements.connectionText.className = 'settings-value alarm';
        }
    }
    
    // Update waveform
    waveData.push(data.current * 1000);
    if (waveData.length > WAVE_MAX_POINTS) {
        waveData.shift();
    }
    drawWaveform();
}

// ============ Waveform Drawing ============
function drawWaveform() {
    const canvas = elements.waveChart;
    const ctx = canvas.getContext('2d');
    const width = canvas.offsetWidth;
    const height = canvas.offsetHeight;
    
    // Set canvas resolution
    canvas.width = width * window.devicePixelRatio;
    canvas.height = height * window.devicePixelRatio;
    ctx.scale(window.devicePixelRatio, window.devicePixelRatio);
    
    // Clear
    ctx.fillStyle = '#0d1321';
    ctx.fillRect(0, 0, width, height);
    
    // Draw grid
    ctx.strokeStyle = '#1a2a3a';
    ctx.lineWidth = 1;
    
    // Horizontal grid lines
    for (let i = 1; i < 4; i++) {
        const y = (height / 4) * i;
        ctx.beginPath();
        ctx.moveTo(0, y);
        ctx.lineTo(width, y);
        ctx.stroke();
    }
    
    // Vertical grid lines
    for (let i = 1; i < 10; i++) {
        const x = (width / 10) * i;
        ctx.beginPath();
        ctx.moveTo(x, 0);
        ctx.lineTo(x, height);
        ctx.stroke();
    }
    
    // Draw waveform
    if (waveData.length < 2) return;
    
    const Y_MIN = 12;
    const Y_MAX = 15;
    const xStep = width / WAVE_MAX_POINTS;
    
    ctx.strokeStyle = '#00a8ff';
    ctx.lineWidth = 2;
    ctx.beginPath();
    
    for (let i = 0; i < waveData.length; i++) {
        let value = waveData[i];
        if (value < Y_MIN) value = Y_MIN;
        if (value > Y_MAX) value = Y_MAX;
        
        const x = i * xStep;
        const y = height - ((value - Y_MIN) / (Y_MAX - Y_MIN)) * height;
        
        if (i === 0) {
            ctx.moveTo(x, y);
        } else {
            ctx.lineTo(x, y);
        }
    }
    ctx.stroke();
    
    // Glow effect
    ctx.strokeStyle = 'rgba(0, 168, 255, 0.3)';
    ctx.lineWidth = 6;
    ctx.stroke();
}

// ============ Navigation ============
document.querySelectorAll('.nav-btn').forEach(btn => {
    btn.addEventListener('click', () => {
        document.querySelectorAll('.nav-btn').forEach(b => b.classList.remove('active'));
        btn.classList.add('active');
        document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
        document.getElementById(`page-${btn.dataset.page}`).classList.add('active');
    });
});

// ============ Event Handlers ============

// Relay control
elements.relaySwitch.addEventListener('change', () => {
    sendCommand('setRelay', elements.relaySwitch.checked);
});

// Threshold - track user edits
elements.thresholdInput.addEventListener('focus', () => {
    elements.thresholdInput._userEdited = true;
});

elements.btnSetThreshold.addEventListener('click', () => {
    const value = parseFloat(elements.thresholdInput.value);
    if (isNaN(value) || value < 0 || value > 100) {
        showToast('Invalid threshold value', true);
        return;
    }
    sendCommand('setThreshold', value);
    elements.thresholdInput._userEdited = false;
});

// Energy reset
elements.btnResetEnergy.addEventListener('click', () => {
    if (confirm('确定要清零能量累计值吗?')) {
        sendCommand('resetEnergy', true);
    }
});

// ============ Initialize ============
function init() {
    console.log('Smart Energy Dashboard v1.0');
    connectWebSocket();
}

// Start
init();
