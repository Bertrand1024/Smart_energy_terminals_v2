/**
 * Smart Energy Terminal - Frontend Application
 */

// ============ Configuration ============
const WS_URL = `ws://${window.location.hostname}:${window.location.port}`;
const HISTORY_KEY = 'energyHistory';
const HISTORY_MAX_RECORDS = 288; // 24 hours at 5-min intervals
const HISTORY_INTERVAL = 5 * 60 * 1000; // 5 minutes in ms

// ============ State ============
let ws = null;
let waveData = [];
const WAVE_MAX_POINTS = 100;
let isConnected = false;
let lastHistorySave = 0;
let historyData = [];
let peakCurrent = 0;
let minCurrent = Infinity;

// ============ DOM Elements ============
const elements = {
    voltage: document.getElementById('voltage'),
    current: document.getElementById('current'),
    power: document.getElementById('power'),
    energy: document.getElementById('energy'),
    // currentValue: removed in v2
    alarmStatus: document.getElementById('alarmStatus'),
    relayStatus: document.getElementById('relayStatus'),
    autoRecloseStatus: document.getElementById('autoRecloseStatus'),
    deviceIP: document.getElementById('deviceIP'),
    connectionStatus: document.getElementById('connectionStatus'),
    // connectionText: removed in v2
    relaySwitch: document.getElementById('relaySwitch'),
    relayLabel: document.getElementById('relayLabel'),
    thresholdInput: document.getElementById('thresholdInput'),
    btnSetThreshold: document.getElementById('btnSetThreshold'),
    btnResetEnergy: document.getElementById('btnResetEnergy'),
    waveChart: document.getElementById('waveChart'),
    btnRefreshHistory: document.getElementById('btnRefreshHistory'),
    recordsList: document.getElementById('recordsList'),
    recordsBody: document.getElementById('recordsBody'),
    peakCurrent: document.getElementById('peakCurrent'),
    minCurrent: document.getElementById('minCurrent'),
    recordCount: document.getElementById('recordCount'),
    toast: document.getElementById('toast')
};

// ============ History Storage ============
function loadHistory() {
    try {
        const saved = localStorage.getItem(HISTORY_KEY);
        if (saved) {
            historyData = JSON.parse(saved);
        }
    } catch (e) {
        console.error('[History] Local load error:', e);
        historyData = [];
    }
    fetchDeviceHistory();
}

async function fetchDeviceHistory() {
    try {
        const response = await fetch('/api/history');
        const data = await response.json();
        
        if (data.success && data.records) {
            console.log(`[History] Loaded ${data.records.length} records from device`);
            
            historyData = data.records.slice(0, 300).map(r => ({
                timestamp: r.timestamp,
                voltage: r.voltage,
                current: r.current,
                power: r.power,
                energy: r.energy
            }));
            
            updateHistoryStats();
            renderRecordsList();
        }
    } catch (e) {
        console.error('[History] Device fetch error:', e);
    }
}

function saveHistory() {
    try {
        localStorage.setItem(HISTORY_KEY, JSON.stringify(historyData));
    } catch (e) {
        console.error('[History] Save error:', e);
    }
}

// function addHistoryRecord(energy, power, current) {
function updateRealtimeStats(energy, current) {
    // Only track peak/min stats in real-time
    if (current > peakCurrent) peakCurrent = current;
    if (current < minCurrent) minCurrent = current;
    
    // We NO LONGER add to historyData list here.
    // The list is only updated when the user clicks "Refresh",
    // fetching the server-side buffer.
    
    updateHistoryStats();
}

function clearHistory() {
    historyData = [];
    peakCurrent = 0;
    minCurrent = Infinity;
    localStorage.removeItem(HISTORY_KEY);
    updateHistoryStats();
    renderRecordsList();
}

function updateHistoryStats() {
    elements.peakCurrent.textContent = peakCurrent > 0 ? `${peakCurrent.toFixed(2)} mA` : '-- mA';
    elements.minCurrent.textContent = minCurrent < Infinity ? `${minCurrent.toFixed(2)} mA` : '-- mA';
    elements.recordCount.textContent = `${historyData.length} 条`;
}

function renderRecordsList() {
    if (!elements.recordsBody) return;
    
    elements.recordsBody.innerHTML = '';
    
    if (historyData.length === 0) {
        elements.recordsBody.innerHTML = '<div class="record-row"><span>暂无数据</span><span></span><span></span><span></span><span></span></div>';
        return;
    }
    
    const records = historyData.slice().reverse();
    records.forEach((record, index) => {
        const row = document.createElement('div');
        row.className = 'record-row';
        const voltage = record.voltage !== undefined ? record.voltage.toFixed(2) : '--';
        const current = record.current !== undefined ? (record.current * 1000).toFixed(2) : '--';
        const power = record.power !== undefined ? (record.power * 1000).toFixed(2) : '--';
        const energy = record.energy !== undefined ? (record.energy * 1000).toFixed(3) : '--';
        row.innerHTML = `
            <span>${historyData.length - index}</span>
            <span>${voltage}</span>
            <span>${current}</span>
            <span>${power}</span>
            <span>${energy}</span>
        `;
        elements.recordsBody.appendChild(row);
    });
}

// ============ Toast Notification ============
let toastTimeout = null;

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
    
    // Clear any existing timeout
    if (toastTimeout) {
        clearTimeout(toastTimeout);
        toastTimeout = null;
    }

    if (elements.toast) {
        // Reset state clearly first
        elements.toast.classList.remove('show');
        elements.toast.classList.remove('error');
        
        // Force reflow
        void elements.toast.offsetWidth;

        elements.toast.innerHTML = `
            <ion-icon name="${isError ? 'alert-circle' : 'checkmark-circle'}"></ion-icon>
            <span class="toast-message">${displayMsg}</span>
        `;
        
        // Add classes
        elements.toast.classList.add('toast-container'); // Ensure base class
        if (isError) elements.toast.classList.add('error');
        elements.toast.classList.add('show');
        
        toastTimeout = setTimeout(() => {
            elements.toast.classList.remove('show');
        }, 3000);
    }
}

// ============ Event Handlers ============

// History refresh button
if (elements.btnRefreshHistory) {
    elements.btnRefreshHistory.onclick = () => {
        fetchDeviceHistory();
        showToast('正在刷新历史数据...');
    };
}

// Relay control
if (elements.relaySwitch) {
    elements.relaySwitch.addEventListener('click', (e) => {
        const newState = elements.relaySwitch.checked;
        sendCommand('setRelay', newState);
    });
}

// Threshold
if (elements.thresholdInput) {
    elements.thresholdInput.addEventListener('focus', () => {
        elements.thresholdInput._userEdited = true;
    });
}

if (elements.btnSetThreshold) {
    elements.btnSetThreshold.addEventListener('click', () => {
        const value = parseFloat(elements.thresholdInput.value);
        if (isNaN(value) || value < 0 || value > 100) {
            showToast('Invalid threshold value', true);
            return;
        }
        sendCommand('setThreshold', value);
        elements.thresholdInput._userEdited = false;
    });
}

// Energy reset
if (elements.btnResetEnergy) {
    elements.btnResetEnergy.addEventListener('click', () => {
        if (confirm('确定要清零能量累计值吗?')) {
            sendCommand('resetEnergy', true);
        }
    });
}

function connectWebSocket() {
    ws = new WebSocket(WS_URL);
    
    ws.onopen = () => {
        console.log('[WS] Connected');
        isConnected = true;
        const txt = document.getElementById('connectionTextSide');
        if (txt) txt.textContent = '服务器已连接...';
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
        const ind = document.getElementById('connectionIndicator');
        const txt = document.getElementById('connectionTextSide');
        if (ind) ind.classList.remove('connected');
        if (txt) txt.textContent = '服务器断开';
        setTimeout(connectWebSocket, 3000);
    };
    
    ws.onerror = (error) => {
        console.error('[WS] Error:', error);
    };
}

function sendCommand(action, value) {
    if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ action, value }));
    } else {
        showToast('Not connected to server', true);
    }
}

function updateDisplay(data) {
    // Update cards
    if (elements.voltage) elements.voltage.textContent = data.voltage.toFixed(2);
    if (elements.current) elements.current.textContent = (data.current * 1000).toFixed(2);
    if (elements.power) elements.power.textContent = (data.power * 1000).toFixed(2);
    if (elements.energy) elements.energy.textContent = data.energy.toFixed(3);
    
    // Status
    const currentMA = data.current * 1000;
    const threshold = data.threshold || 20.0;
    
    if (elements.alarmStatus) {
        if (currentMA > threshold) {
            elements.alarmStatus.textContent = '报警!';
            elements.alarmStatus.className = 'value-tag alarm'; // Fixed class
        } else {
            elements.alarmStatus.textContent = '正常';
            elements.alarmStatus.className = 'value-tag normal'; // Fixed class
        }
    }
    
    // Relay
    // Only update if visually different to avoid glitching during user interaction
    if (elements.relaySwitch) {
         if (elements.relaySwitch.checked !== data.relay) {
             elements.relaySwitch.checked = data.relay;
         }
    }
    if (elements.relayLabel) elements.relayLabel.textContent = data.relay ? '开启' : '关闭';

    // Update Status Card
    if (elements.relayStatus) {
        elements.relayStatus.textContent = data.relay ? '已通电' : '已断开';
        elements.relayStatus.className = data.relay ? 'value-tag normal' : 'value-tag alarm'; // Green for ON, Red for OFF
    }
    if (elements.autoRecloseStatus) {
        elements.autoRecloseStatus.textContent = data.autoReclose ? '开启' : '关闭';
        elements.autoRecloseStatus.className = data.autoReclose ? 'value-tag info' : 'value-tag'; // Blue for ON, Gray for OFF
    }
    
    // Threshold
    if (data.threshold !== undefined && elements.thresholdInput && !elements.thresholdInput._userEdited) {
        elements.thresholdInput.value = data.threshold.toFixed(1);
    }
    
    // Connection Status (Sidebar)
    if (data.connected !== undefined) {
        const sideInd = document.getElementById('connectionIndicator');
        const sideTxt = document.getElementById('connectionTextSide');
        
        if (data.connected) {
            if (sideInd) sideInd.classList.add('connected');
            if (sideTxt) sideTxt.textContent = '设备在线';
        } else {
            if (sideInd) sideInd.classList.remove('connected');
            if (sideTxt) sideTxt.textContent = '设备离线';
        }
    }
    
    // Waveform
    waveData.push(data.current * 1000);
    if (waveData.length > WAVE_MAX_POINTS) {
        waveData.shift();
    }
    drawWaveform();
    
    // History Stats (Real-time)
    updateRealtimeStats(data.energy, currentMA);
}

function drawWaveform() {
    const canvas = elements.waveChart;
    if (!canvas) return;
    
    const ctx = canvas.getContext('2d');
    const width = canvas.offsetWidth;
    const height = canvas.offsetHeight;
    
    if (width === 0 || height === 0) return;
    
    // Setup high-DPI canvas
    const dpr = window.devicePixelRatio || 1;
    canvas.width = width * dpr;
    canvas.height = height * dpr;
    ctx.scale(dpr, dpr);
    
    ctx.clearRect(0, 0, width, height);

    // Padding for axis labels
    const padding = { top: 10, right: 10, bottom: 20, left: 35 };
    const plotWidth = width - padding.left - padding.right;
    const plotHeight = height - padding.top - padding.bottom;
    
    // Settings
    const Y_MIN = 12; // mA
    const Y_MAX = 15; // mA
    
    // Draw Axis Lines
    ctx.strokeStyle = 'rgba(255, 255, 255, 0.2)';
    ctx.lineWidth = 1;
    ctx.beginPath();
    // Y-axis line
    ctx.moveTo(padding.left, padding.top);
    ctx.lineTo(padding.left, height - padding.bottom);
    // X-axis line
    ctx.lineTo(width - padding.right, height - padding.bottom);
    ctx.stroke();

    // Draw Y-Axis Labels (Current)
    ctx.fillStyle = 'rgba(255, 255, 255, 0.6)';
    ctx.font = '10px Inter, sans-serif';
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';
    
    const ySteps = 5;
    for (let i = 0; i <= ySteps; i++) {
        const value = Y_MIN + (Y_MAX - Y_MIN) * (i / ySteps);
        const y = (height - padding.bottom) - (i / ySteps) * plotHeight;
        
        ctx.fillText(value.toFixed(1), padding.left - 5, y);
        
        // Grid line
        ctx.beginPath();
        ctx.strokeStyle = 'rgba(255, 255, 255, 0.05)';
        ctx.moveTo(padding.left, y);
        ctx.lineTo(width - padding.right, y);
        ctx.stroke();
    }

    // Draw X-Axis Labels (Time)
    ctx.textAlign = 'center';
    ctx.textBaseline = 'top';
    const xSteps = 4; // 0, 25, 50, 75, 100
    // Total time is roughly WAVE_MAX_POINTS * interval (100 * 1s = 100s)
    
    for (let i = 0; i <= xSteps; i++) {
        const x = padding.left + (i / xSteps) * plotWidth;
        // Label: -100s, -75s, ... 0s
        const timeLabel = `${Math.round(-(1 - i/xSteps) * 100)}s`;
        
        ctx.fillText(timeLabel, x, height - padding.bottom + 5);
        
        // Grid line
        if (i > 0) { // Don't draw over y-axis
            ctx.beginPath();
            ctx.strokeStyle = 'rgba(255, 255, 255, 0.05)';
            ctx.moveTo(x, padding.top);
            ctx.lineTo(x, height - padding.bottom);
            ctx.stroke();
        }
    }

    if (waveData.length < 2) return;
    
    // Draw Waveform
    const xStep = plotWidth / (WAVE_MAX_POINTS - 1); // -1 to fill width
    
    const gradient = ctx.createLinearGradient(0, 0, width, 0);
    gradient.addColorStop(0, 'rgba(79, 172, 254, 0.5)');
    gradient.addColorStop(1, '#4facfe');
    
    ctx.strokeStyle = gradient;
    ctx.lineWidth = 2;
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.beginPath();
    
    for (let i = 0; i < waveData.length; i++) {
        let value = waveData[i];
        // Clamp for display
        if (value < Y_MIN) value = Y_MIN;
        if (value > Y_MAX) value = Y_MAX;
        
        const x = padding.left + i * xStep;
        // Invert Y: value increase goes UP
        const normalizedY = (value - Y_MIN) / (Y_MAX - Y_MIN);
        const y = (height - padding.bottom) - normalizedY * plotHeight;
        
        if (i === 0) {
            ctx.moveTo(x, y);
        } else {
            ctx.lineTo(x, y);
        }
    }
    ctx.stroke();
    
    // Glow effect
    ctx.shadowBlur = 10;
    ctx.shadowColor = '#4facfe';
    ctx.stroke();
    ctx.shadowBlur = 0;
}

// ============ Navigation ============
const navItems = document.querySelectorAll('.nav-item');
navItems.forEach(btn => {
    btn.addEventListener('click', () => {
        navItems.forEach(b => b.classList.remove('active'));
        btn.classList.add('active');
        
        document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
        document.getElementById(`page-${btn.dataset.page}`).classList.add('active');
        
        if (window.innerWidth <= 768) {
            document.querySelector('.sidebar').classList.remove('active');
        }
    });
});

const menuToggle = document.getElementById('menuToggle');
if (menuToggle) {
    menuToggle.addEventListener('click', () => {
        document.querySelector('.sidebar').classList.toggle('active');
    });
}

function updateDate() {
    const el = document.getElementById('dateDisplay');
    if (el) {
        const now = new Date();
        el.textContent = now.toLocaleTimeString('en-US', { hour12: false });
    }
}
setInterval(updateDate, 1000);
updateDate();

// Initialize
function init() {
    console.log('Smart Energy Dashboard v1.1 - Cleaned');
    
    // Ensure toast is hidden on startup
    if (elements.toast) {
        elements.toast.classList.remove('show');
    }

    loadHistory();
    updateHistoryStats();
    connectWebSocket();
    lastHistorySave = Date.now();
    
    // Initialize OTA handlers
    initOtaHandlers();
}

// ============ OTA Firmware Update ============
let otaFile = null;
let otaPollingInterval = null;

function initOtaHandlers() {
    const fileInput = document.getElementById('firmwareFile');
    const btnSelect = document.getElementById('btnSelectFirmware');
    const btnStart = document.getElementById('btnStartOta');
    const fileNameEl = document.getElementById('firmwareName');
    
    if (!fileInput || !btnSelect || !btnStart) return;
    
    // File selection
    btnSelect.addEventListener('click', () => fileInput.click());
    
    fileInput.addEventListener('change', (e) => {
        const file = e.target.files[0];
        if (file) {
            const ext = file.name.split('.').pop().toLowerCase();
            if (!['bin', 'hex', 'elf'].includes(ext)) {
                showToast('请选择 .bin, .hex 或 .elf 固件文件', 'error');
                return;
            }
            otaFile = file;
            fileNameEl.textContent = `${file.name} (${(file.size / 1024).toFixed(1)} KB)`;
            btnStart.disabled = false;
        }
    });
    
    // Start OTA
    btnStart.addEventListener('click', async () => {
        if (!otaFile) {
            showToast('请先选择固件文件', 'error');
            return;
        }
        
        let confirmMsg = '确定要开始固件升级吗？设备将在升级后自动重启。';
        if (!otaFile.name.endsWith('.bin')) {
            confirmMsg += '\n注意：非 .bin 文件将由服务器自动转换，请确保该文件适用于本设备地址空间。';
        }
        
        if (!confirm(confirmMsg)) {
            return;
        }
        
        btnStart.disabled = true;
        btnSelect.disabled = true;
        
        document.getElementById('otaProgress').style.display = 'flex';
        
        try {
            // 1. Upload firmware
            updateOtaProgress(2, '正在上传并处理固件...');
            
            const arrayBuffer = await otaFile.arrayBuffer();
            // Append filename to URL for server-side extension detection
            const response = await fetch(`/api/ota/upload?filename=${encodeURIComponent(otaFile.name)}`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/octet-stream' },
                body: arrayBuffer
            });
            
            if (!response.ok) {
                const errData = await response.json();
                throw new Error(errData.error || 'Upload failed');
            }
            
            // 2. Start flash process
            updateOtaProgress(5, '正在写入固件...');
            
            fetch('/api/ota/flash', { method: 'POST' })
                .then(r => r.json())
                .then(data => {
                    if (!data.success) {
                        throw new Error(data.error || 'Flash failed');
                    }
                })
                .catch(err => {
                    showToast(`升级失败: ${err.message}`, 'error');
                });
            
            // 3. Poll progress
            startOtaProgressPolling();
            
        } catch (err) {
            showToast(`升级失败: ${err.message}`, 'error');
            resetOtaUI();
        }
    });
}

function updateOtaProgress(progress, message) {
    const fillEl = document.getElementById('otaProgressFill');
    const percentEl = document.getElementById('otaProgressPercent');
    const textEl = document.getElementById('otaProgressText');
    
    if (fillEl) fillEl.style.width = `${progress}%`;
    if (percentEl) percentEl.textContent = `${progress}%`;
    if (textEl) textEl.textContent = message || '';
}

function startOtaProgressPolling() {
    if (otaPollingInterval) clearInterval(otaPollingInterval);
    
    otaPollingInterval = setInterval(async () => {
        try {
            const response = await fetch('/api/ota/status');
            const data = await response.json();
            
            updateOtaProgress(data.progress, data.message);
            
            if (data.status === 'complete') {
                clearInterval(otaPollingInterval);
                showToast('固件升级成功！设备正在重启...', 'success');
                resetOtaUI();
            } else if (data.status === 'error') {
                clearInterval(otaPollingInterval);
                showToast(`升级失败: ${data.message}`, 'error');
                resetOtaUI();
            }
        } catch (err) {
            console.error('[OTA] Poll error:', err);
        }
    }, 500);
}

function resetOtaUI() {
    const btnStart = document.getElementById('btnStartOta');
    const btnSelect = document.getElementById('btnSelectFirmware');
    const fileNameEl = document.getElementById('firmwareName');
    const progressEl = document.getElementById('otaProgress');
    
    if (btnStart) btnStart.disabled = true;
    if (btnSelect) btnSelect.disabled = false;
    if (fileNameEl) fileNameEl.textContent = '未选择文件';
    if (progressEl) progressEl.style.display = 'none';
    
    otaFile = null;
    document.getElementById('firmwareFile').value = '';
}

init();
