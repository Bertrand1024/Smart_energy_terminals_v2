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
let waveChart = null;  // Chart.js instance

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
        elements.recordsBody.innerHTML = `
            <div class="table-row">
                <div class="table-col index">--</div>
                <div class="table-col">暂无数据</div>
                <div class="table-col">--</div>
                <div class="table-col">--</div>
                <div class="table-col">--</div>
            </div>
        `;
        return;
    }

    const records = historyData.slice().reverse();
    records.forEach((record, index) => {
        const row = document.createElement('div');
        row.className = 'table-row';
        const voltage = record.voltage !== undefined ? record.voltage.toFixed(2) : '--';
        const current = record.current !== undefined ? (record.current * 1000).toFixed(2) : '--';
        const power = record.power !== undefined ? (record.power * 1000).toFixed(2) : '--';
        const energy = record.energy !== undefined ? (record.energy * 1000).toFixed(3) : '--';

        row.innerHTML = `
            <div class="table-col index">${historyData.length - index}</div>
            <div class="table-col">${voltage}</div>
            <div class="table-col">${current}</div>
            <div class="table-col">${power}</div>
            <div class="table-col">${energy}</div>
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

// History export buttons
const btnExportCSV = document.getElementById('btnExportCSV');
const btnExportJSON = document.getElementById('btnExportJSON');

if (btnExportCSV) {
    btnExportCSV.onclick = () => exportHistory('csv');
}

if (btnExportJSON) {
    btnExportJSON.onclick = () => exportHistory('json');
}

async function exportHistory(format) {
    try {
        showToast(`正在导出${format.toUpperCase()}文件...`);

        const response = await fetch(`/api/history/export?format=${format}`);

        if (!response.ok) {
            const errorData = await response.json();
            throw new Error(errorData.error || 'Export failed');
        }

        // Get filename from Content-Disposition header
        const contentDisposition = response.headers.get('Content-Disposition');
        let filename = `energy_history.${format}`;

        if (contentDisposition) {
            const filenameMatch = contentDisposition.match(/filename="(.+)"/);
            if (filenameMatch) {
                filename = filenameMatch[1];
            }
        }

        // Download blob
        const blob = await response.blob();
        const url = window.URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = filename;
        document.body.appendChild(a);
        a.click();
        window.URL.revokeObjectURL(url);
        document.body.removeChild(a);

        showToast(`${format.toUpperCase()}导出成功!`);

    } catch (err) {
        console.error('[Export] Error:', err);
        showToast(`导出失败: ${err.message}`, true);
    }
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
        updateConnectionStatus(true, '服务器已连接');
    };

    ws.onmessage = (event) => {
        try {
            const msg = JSON.parse(event.data);
            if (msg.type === 'data') {
                updateDisplay(msg);
                // Update device connection status
                if (msg.connected !== undefined) {
                    updateDeviceConnectionStatus(msg.connected);
                }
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
        updateConnectionStatus(false, '服务器断开');
        updateDeviceConnectionStatus(false);
        setTimeout(connectWebSocket, 3000);
    };

    ws.onerror = (error) => {
        console.error('[WS] Error:', error);
    };
}

// Update WebSocket server connection status
function updateConnectionStatus(connected, message) {
    const ind = document.getElementById('connectionIndicator');
    const txt = document.getElementById('connectionTextSide');

    if (ind) {
        ind.className = `status-indicator ${connected ? 'connected' : 'disconnected'}`;
    }
    if (txt) {
        txt.textContent = message || (connected ? '已连接' : '断开');
    }
}

// Update Modbus device connection status
function updateDeviceConnectionStatus(connected) {
    const deviceIP = document.getElementById('deviceIP');
    if (deviceIP) {
        // Get base IP (remove any status text)
        const baseIP = deviceIP.textContent.replace(/ \(在线\)| \(离线\)/g, '').trim();

        if (connected) {
            deviceIP.className = 'value-tag normal';
            deviceIP.textContent = baseIP + ' (在线)';
        } else {
            deviceIP.className = 'value-tag alarm';
            deviceIP.textContent = baseIP + ' (离线)';
        }
    }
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

    // Waveform - Update Chart.js
    waveData.push(currentMA);
    if (waveData.length > WAVE_MAX_POINTS) {
        waveData.shift();
    }

    // Update or create chart
    if (waveChart) {
        waveChart.data.datasets[0].data = [...waveData];
        waveChart.update('none');  // 'none' mode for smooth real-time updates
    }

    // History Stats (Real-time)
    updateRealtimeStats(data.energy, currentMA);
}

// ============ Chart.js Waveform ============
function initWaveChart() {
    const canvas = elements.waveChart;
    if (!canvas) return;

    const ctx = canvas.getContext('2d');

    waveChart = new Chart(ctx, {
        type: 'line',
        data: {
            labels: Array(WAVE_MAX_POINTS).fill(''),
            datasets: [{
                label: '电流波形',
                data: Array(WAVE_MAX_POINTS).fill(null),
                borderColor: '#4facfe',
                backgroundColor: 'rgba(79, 172, 254, 0.1)',
                borderWidth: 2,
                tension: 0.4,
                fill: true,
                pointRadius: 0,
                pointHoverRadius: 0
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            animation: {
                duration: 0  // Disable animation for real-time performance
            },
            interaction: {
                enabled: false  // Disable tooltips for performance
            },
            scales: {
                y: {
                    min: 12,
                    max: 15,
                    grid: {
                        color: 'rgba(255, 255, 255, 0.05)',
                        drawBorder: false
                    },
                    ticks: {
                        color: 'rgba(255, 255, 255, 0.6)',
                        font: { size: 10 },
                        stepSize: 0.5,
                        callback: function(value) {
                            return value.toFixed(1) + ' mA';
                        }
                    }
                },
                x: {
                    grid: {
                        display: false,
                        drawBorder: false
                    },
                    ticks: {
                        display: false  // Hide x-axis labels
                    }
                }
            },
            plugins: {
                legend: {
                    display: false
                },
                tooltip: {
                    enabled: false  // Disable tooltips
                }
            }
        }
    });

    console.log('[Chart] Waveform chart initialized');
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
    console.log('Smart Energy Dashboard v2.0 - Chart.js Enhanced');

    // Ensure toast is hidden on startup
    if (elements.toast) {
        elements.toast.classList.remove('show');
    }

    // Initialize Chart.js waveform
    initWaveChart();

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
let otaStartTime = null;
let otaLastProgress = 0;
let otaLastUpdate = null;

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
                showToast('请选择 .bin, .hex 或 .elf 固件文件', true);
                return;
            }
            otaFile = file;
            const sizeKB = (file.size / 1024).toFixed(1);
            const sizeMB = (file.size / 1024 / 1024).toFixed(2);
            const sizeStr = sizeMB > 0.1 ? `${sizeMB} MB` : `${sizeKB} KB`;
            fileNameEl.textContent = `${file.name} (${sizeStr})`;
            btnStart.disabled = false;
        }
    });
    
    // Start OTA
    btnStart.addEventListener('click', async () => {
        if (!otaFile) {
            showToast('请先选择固件文件', true);
            return;
        }

        // Enhanced confirmation dialog with detailed info
        const sizeKB = (otaFile.size / 1024).toFixed(1);
        const sizeMB = (otaFile.size / 1024 / 1024).toFixed(2);
        const estimatedTime = Math.ceil(otaFile.size / 1024 / 8); // ~8KB/s

        let confirmMsg = `⚠️ 确认开始固件升级？\n\n` +
            `📁 文件: ${otaFile.name}\n` +
            `📦 大小: ${sizeMB > 0.1 ? sizeMB + ' MB' : sizeKB + ' KB'}\n` +
            `⏱️ 预计: ~${estimatedTime}秒\n\n` +
            `⚠️ 注意:\n` +
            `• 请勿关闭浏览器\n` +
            `• 设备将自动重启\n` +
            `• 确保供电稳定\n`;

        if (!otaFile.name.endsWith('.bin')) {
            confirmMsg += `• 文件将自动转换\n`;
        }

        confirmMsg += `\n是否继续？`;

        if (!confirm(confirmMsg)) {
            return;
        }

        // Update UI
        btnStart.disabled = true;
        btnSelect.disabled = true;
        btnStart.innerHTML = '<ion-icon name="hourglass-outline"></ion-icon> 升级中...';

        document.getElementById('otaProgress').style.display = 'flex';

        // Initialize tracking
        otaStartTime = Date.now();
        otaLastProgress = 0;
        otaLastUpdate = Date.now();

        try {
            // 1. Upload firmware
            updateOtaProgress(0, '正在上传...', 'uploading');

            const arrayBuffer = await otaFile.arrayBuffer();
            const firmware = new Uint8Array(arrayBuffer);

            console.log(`[OTA] Uploading firmware: ${firmware.length} bytes`);

            const response = await fetch(`/api/ota/upload?filename=${encodeURIComponent(otaFile.name)}`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/octet-stream'
                },
                body: firmware
            });

            if (!response.ok) {
                const errData = await response.json();
                throw new Error(errData.error || 'Upload failed');
            }

            const uploadResult = await response.json();
            console.log(`[OTA] Upload successful: ${uploadResult.size} bytes`);

            // 2. Start flash process
            updateOtaProgress(5, '正在擦除Flash...', 'erasing');

            fetch('/api/ota/flash', { method: 'POST' })
                .then(r => r.json())
                .then(data => {
                    if (!data.success) {
                        throw new Error(data.error || 'Flash failed');
                    }
                })
                .catch(err => {
                    throw new Error(`烧录失败: ${err.message}`);
                });

            // 3. Poll progress
            startOtaProgressPolling();

        } catch (err) {
            console.error('[OTA] Error:', err);
            showToast(`升级失败: ${err.message}`, true);
            resetOtaUI();
        }
    });
}

function updateOtaProgress(progress, message, status = null) {
    const fillEl = document.getElementById('otaProgressFill');
    const percentEl = document.getElementById('otaProgressPercent');
    const textEl = document.getElementById('otaProgressText');

    if (fillEl) fillEl.style.width = `${progress}%`;
    if (percentEl) percentEl.textContent = `${progress}%`;

    // Update status message (simplified, no speed/ETA)
    if (textEl) {
        textEl.textContent = message;

        // Update text color based on status
        textEl.className = 'progress-status';
        if (status === 'error') {
            textEl.style.color = 'var(--danger)';
        } else if (status === 'complete') {
            textEl.style.color = 'var(--success)';
        } else if (status === 'erasing' || status === 'verifying') {
            textEl.style.color = 'var(--warning)';
        } else {
            textEl.style.color = 'var(--text-primary)';
        }
    }

    // Track progress for potential future use
    if (otaStartTime && progress > otaLastProgress) {
        otaLastProgress = progress;
        otaLastUpdate = Date.now();
    }
}

function startOtaProgressPolling() {
    if (otaPollingInterval) clearInterval(otaPollingInterval);

    otaPollingInterval = setInterval(async () => {
        try {
            const response = await fetch('/api/ota/status');
            const data = await response.json();

            // Map status to visual indicator
            let status = null;
            if (data.status === 'erasing') {
                status = 'erasing';
            } else if (data.status === 'verifying') {
                status = 'verifying';
            } else if (data.status === 'flashing') {
                status = 'flashing';
            } else if (data.status === 'complete') {
                status = 'complete';
            } else if (data.status === 'error') {
                status = 'error';
            }

            updateOtaProgress(data.progress, data.message, status);

            if (data.status === 'complete') {
                clearInterval(otaPollingInterval);
                otaPollingInterval = null;

                // Show success message
                showToast('✅ 固件升级成功！设备正在重启...', false);

                // Reset UI after delay
                setTimeout(() => {
                    resetOtaUI();
                }, 3000);

            } else if (data.status === 'error') {
                clearInterval(otaPollingInterval);
                otaPollingInterval = null;

                // Show error message
                showToast(`❌ 升级失败: ${data.message}`, true);
                resetOtaUI();
            }

        } catch (err) {
            console.error('[OTA] Poll error:', err);
            // Don't reset UI on network error, just log it
        }
    }, 300); // Poll every 300ms for smoother updates
}

function resetOtaUI() {
    const btnStart = document.getElementById('btnStartOta');
    const btnSelect = document.getElementById('btnSelectFirmware');
    const fileNameEl = document.getElementById('firmwareName');
    const progressEl = document.getElementById('otaProgress');

    if (btnStart) {
        btnStart.disabled = true;
        btnStart.innerHTML = '<ion-icon name="rocket-outline"></ion-icon> 开始升级';
    }
    if (btnSelect) btnSelect.disabled = false;
    if (fileNameEl) fileNameEl.textContent = '未选择文件';
    if (progressEl) {
        // Hide progress with a fade effect
        progressEl.style.opacity = '0';
        setTimeout(() => {
            progressEl.style.display = 'none';
            progressEl.style.opacity = '1';
        }, 300);
    }

    // Reset tracking variables
    otaFile = null;
    otaStartTime = null;
    otaLastProgress = 0;
    otaLastUpdate = null;

    // Reset file input
    const fileInput = document.getElementById('firmwareFile');
    if (fileInput) fileInput.value = '';

    // Clear polling
    if (otaPollingInterval) {
        clearInterval(otaPollingInterval);
        otaPollingInterval = null;
    }
}

init();
