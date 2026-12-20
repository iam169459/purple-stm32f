const canvas = document.getElementById('canvas');
const modulesLayer = document.getElementById('modules');
const wiresSvg = document.getElementById('wires');
const deleteWireButton = document.getElementById('delete-wire');
const globalStatus = document.getElementById('global-status');
const faultBanner = document.getElementById('fault-banner');
const panelPreview = document.getElementById('panel-preview');
const panelPlaceholder = document.getElementById('panel-placeholder');
const firmwareStatus = document.getElementById('firmware-status');

const moduleWidth = 220;
const moduleHeight = 112;
let modules = [];
let wires = [];
let selectedWire = null;
let wireSequence = 0;
let wireDraft = null;
let tool = 'select';
let currentFrame = 'menu';
let previewUrl = null;
let battery = 100;
let fault = null;

function initialModules() {
  const width = canvas.clientWidth || 900;
  const right = Math.max(40, width - moduleWidth - 50);
  const center = Math.max(40, (width - moduleWidth) / 2);
  return [
    { id: 'mcu', title: 'STM32F401CCU6', subtitle: 'Cortex-M4 · 48 MHz', footer: '256 KB flash · 64 KB RAM', x: 50, y: 40, accent: '#2563eb' },
    { id: 'lcd', title: 'ST7735 1.8” TFT', subtitle: '128×160 · RGB565', footer: 'SPI1 · CS PA4', x: right, y: 40, accent: '#7c3aed' },
    { id: 'buttons', title: '4 Buttons', subtitle: 'UP · DOWN · OK · BACK', footer: 'Active low', x: 50, y: 230, accent: '#d97706' },
    { id: 'sd', title: 'SD Card', subtitle: 'FAT16/32 · SPI1', footer: 'CS PB6', x: right, y: 230, accent: '#0891b2' },
    { id: 'uart', title: 'UART CLI', subtitle: 'USART2 · 115200', footer: 'PA2 TX · PA3 RX', x: 50, y: 420, accent: '#0f766e' },
    { id: 'led', title: 'Status LED', subtitle: 'PC13 · active low', footer: 'Boot heartbeat', x: right, y: 420, accent: '#be123c' },
    { id: 'power', title: 'Power / Battery', subtitle: '3.3 V rail', footer: 'Simulated source', x: center, y: 590, accent: '#475569' },
  ];
}

function initialWires() {
  wireSequence = 3;
  return [
    { id: 'wire-1', from: { module: 'power', port: 'out' }, to: { module: 'mcu', port: 'in' } },
    { id: 'wire-2', from: { module: 'mcu', port: 'out' }, to: { module: 'lcd', port: 'in' } },
    { id: 'wire-3', from: { module: 'mcu', port: 'out' }, to: { module: 'buttons', port: 'in' } },
  ];
}

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function portElement(endpoint) {
  return document.querySelector(`.module[data-module="${endpoint.module}"] .port.${endpoint.port}`);
}

function portCenter(endpoint) {
  const element = portElement(endpoint);
  if (!element) return { x: 0, y: 0 };
  const canvasRect = canvas.getBoundingClientRect();
  const rect = element.getBoundingClientRect();
  return {
    x: rect.left - canvasRect.left + rect.width / 2,
    y: rect.top - canvasRect.top + rect.height / 2,
  };
}

function wirePath(x1, y1, x2, y2) {
  const direction = x2 >= x1 ? 1 : -1;
  const bend = Math.max(40, Math.abs(x2 - x1) * 0.4) * direction;
  return `M ${x1} ${y1} C ${x1 + bend} ${y1}, ${x2 - bend} ${y2}, ${x2} ${y2}`;
}

function renderWires() {
  wiresSvg.innerHTML = '';
  for (const wire of wires) {
    const start = portCenter(wire.from);
    const end = portCenter(wire.to);
    const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
    path.setAttribute('d', wirePath(start.x, start.y, end.x, end.y));
    path.setAttribute('class', `wire${selectedWire === wire.id ? ' selected' : ''}`);
    path.addEventListener('click', () => {
      selectedWire = wire.id;
      renderWires();
    });
    wiresSvg.appendChild(path);
  }
  deleteWireButton.disabled = !selectedWire;
}

function attachModuleEvents(element, module) {
  const header = element.querySelector('.module-header');
  let drag = null;

  header.addEventListener('pointerdown', (event) => {
    if (event.button !== 0) return;
    event.preventDefault();
    drag = {
      pointerId: event.pointerId,
      startX: event.clientX,
      startY: event.clientY,
      originX: module.x,
      originY: module.y,
    };
    header.setPointerCapture(event.pointerId);
  });

  header.addEventListener('pointermove', (event) => {
    if (!drag || drag.pointerId !== event.pointerId) return;
    module.x = clamp(drag.originX + event.clientX - drag.startX, 0, canvas.clientWidth - moduleWidth);
    module.y = clamp(drag.originY + event.clientY - drag.startY, 0, canvas.clientHeight - moduleHeight);
    element.style.left = `${module.x}px`;
    element.style.top = `${module.y}px`;
    renderWires();
  });

  const endDrag = (event) => {
    if (drag && drag.pointerId === event.pointerId) drag = null;
  };
  header.addEventListener('pointerup', endDrag);
  header.addEventListener('pointercancel', endDrag);

  for (const side of ['in', 'out']) {
    const port = element.querySelector(`.port.${side}`);
    port.addEventListener('pointerdown', (event) => {
      if (event.button !== 0 || tool !== 'wire') return;
      event.preventDefault();
      event.stopPropagation();
      wireDraft = { from: { module: module.id, port: side }, path: null };
      const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
      path.setAttribute('class', 'wire-draft');
      wiresSvg.appendChild(path);
      wireDraft.path = path;
      port.setPointerCapture(event.pointerId);
      updateWireDraft(event.clientX, event.clientY);
    });

    port.addEventListener('pointermove', (event) => {
      if (!wireDraft) return;
      updateWireDraft(event.clientX, event.clientY);
    });

    port.addEventListener('pointerup', (event) => {
      if (!wireDraft) return;
      const target = document.elementFromPoint(event.clientX, event.clientY);
      const portTarget = target && target.closest ? target.closest('.port') : null;
      if (portTarget && portTarget.dataset.module !== wireDraft.from.module) {
        addWire(wireDraft.from, { module: portTarget.dataset.module, port: portTarget.dataset.port });
      }
      wireDraft.path.remove();
      wireDraft = null;
    });

    port.addEventListener('pointercancel', () => {
      if (wireDraft) wireDraft.path.remove();
      wireDraft = null;
    });
  }
}

function updateWireDraft(clientX, clientY) {
  if (!wireDraft) return;
  const start = portCenter(wireDraft.from);
  const rect = canvas.getBoundingClientRect();
  const x = clientX - rect.left;
  const y = clientY - rect.top;
  wireDraft.path.setAttribute('d', wirePath(start.x, start.y, x, y));
}

function addWire(from, to) {
  const duplicate = wires.some((wire) =>
    (wire.from.module === from.module && wire.from.port === from.port && wire.to.module === to.module && wire.to.port === to.port) ||
    (wire.from.module === to.module && wire.from.port === to.port && wire.to.module === from.module && wire.to.port === from.port));
  if (duplicate) return;
  const wire = { id: `wire-${++wireSequence}`, from, to };
  wires.push(wire);
  selectedWire = wire.id;
  renderWires();
  updateTelemetry();
}

function renderModules() {
  modulesLayer.innerHTML = '';
  for (const module of modules) {
    const element = document.createElement('div');
    element.className = 'module';
    element.dataset.module = module.id;
    element.style.left = `${module.x}px`;
    element.style.top = `${module.y}px`;
    element.style.setProperty('--accent', module.accent);

    const header = document.createElement('div');
    header.className = 'module-header';
    const title = document.createElement('h3');
    title.textContent = module.title;
    const subtitle = document.createElement('p');
    subtitle.textContent = module.subtitle;
    header.append(title, subtitle);

    const footer = document.createElement('div');
    footer.className = 'module-footer';
    const footerText = document.createElement('span');
    footerText.textContent = module.footer;
    const footerState = document.createElement('span');
    footerState.textContent = module.id === 'power' ? 'SOURCE' : 'MODULE';
    footer.append(footerText, footerState);

    element.append(header, footer);
    for (const side of ['in', 'out']) {
      const port = document.createElement('div');
      port.className = `port ${side}`;
      port.dataset.module = module.id;
      port.dataset.port = side;
      port.title = `${module.title} ${side} port`;
      element.appendChild(port);
    }
    modulesLayer.appendChild(element);
    attachModuleEvents(element, module);
  }
  renderWires();
}

function connectedModules() {
  const adjacency = new Map(modules.map((module) => [module.id, new Set()]));
  for (const wire of wires) {
    if (!adjacency.has(wire.from.module) || !adjacency.has(wire.to.module)) continue;
    adjacency.get(wire.from.module).add(wire.to.module);
    adjacency.get(wire.to.module).add(wire.from.module);
  }
  const seen = new Set(['mcu']);
  const queue = ['mcu'];
  while (queue.length) {
    const current = queue.shift();
    for (const next of adjacency.get(current) || []) {
      if (!seen.has(next)) {
        seen.add(next);
        queue.push(next);
      }
    }
  }
  return seen;
}

function setText(id, value) {
  document.getElementById(id).textContent = value;
}

function updateTelemetry() {
  const connected = connectedModules();
  const loads = { lcd: 0.045, sd: 0.025, buttons: 0.005, uart: 0.01, led: 0.002 };
  let current = 0.06;
  for (const [id, load] of Object.entries(loads)) {
    if (connected.has(id)) current += load;
  }
  let voltage = 3.3 - current * 0.04;
  let temperature = 32 + current * 6;

  if (fault === 'overcurrent') {
    current = 2.4;
    voltage = 2.1;
    temperature = 78;
  } else if (fault === 'overtemperature') {
    current = Math.max(current, 0.9);
    temperature = 118;
  }

  const power = voltage * current;
  setText('battery', `${battery.toFixed(1)}%`);
  setText('voltage', `${voltage.toFixed(2)} V`);
  setText('current', `${current.toFixed(3)} A`);
  setText('power', `${power.toFixed(2)} W`);
  setText('temperature', `${temperature.toFixed(0)} °C`);
  setText('display-state', fault ? 'FAULT' : connected.has('lcd') ? 'ONLINE' : 'NO SIGNAL');

  globalStatus.textContent = fault ? 'SYSTEM FAULT' : 'SYSTEM OK';
  globalStatus.className = `status-pill ${fault ? 'danger' : 'ok'}`;
  if (fault) {
    faultBanner.classList.remove('hidden');
    faultBanner.textContent = fault === 'overcurrent'
      ? 'OVERCURRENT — simulated fuse blown. Clear the fault or disconnect the load.'
      : 'CPU OVERTEMPERATURE — simulated thermal shutdown.';
  } else {
    faultBanner.classList.add('hidden');
    faultBanner.textContent = '';
  }
}

async function loadFrame(frame) {
  currentFrame = frame;
  firmwareStatus.textContent = 'Loading emulated frame…';
  try {
    const response = await fetch(`/api/frame?frame=${encodeURIComponent(frame)}`);
    if (!response.ok) throw new Error(`Frame request failed (${response.status})`);
    const blob = await response.blob();
    if (previewUrl) URL.revokeObjectURL(previewUrl);
    previewUrl = URL.createObjectURL(blob);
    panelPreview.src = previewUrl;
    panelPreview.style.display = 'block';
    panelPlaceholder.style.display = 'none';
    firmwareStatus.textContent = '128×160 · emulated panel';
  } catch (error) {
    panelPreview.style.display = 'none';
    panelPlaceholder.style.display = 'block';
    panelPlaceholder.textContent = 'Firmware preview unavailable';
    firmwareStatus.textContent = error.message;
  }
}

function setTool(nextTool) {
  tool = nextTool;
  canvas.classList.toggle('wire-mode', tool === 'wire');
  document.getElementById('select-tool').classList.toggle('active', tool === 'select');
  document.getElementById('wire-tool').classList.toggle('active', tool === 'wire');
}

document.getElementById('select-tool').addEventListener('click', () => setTool('select'));
document.getElementById('wire-tool').addEventListener('click', () => setTool('wire'));
document.getElementById('delete-wire').addEventListener('click', () => {
  wires = wires.filter((wire) => wire.id !== selectedWire);
  selectedWire = null;
  renderWires();
  updateTelemetry();
});
document.getElementById('reset-layout').addEventListener('click', () => {
  modules = initialModules();
  wires = initialWires();
  selectedWire = null;
  renderModules();
  updateTelemetry();
});
document.getElementById('run-firmware').addEventListener('click', () => loadFrame(currentFrame));
document.getElementById('overcurrent').addEventListener('click', () => {
  fault = 'overcurrent';
  updateTelemetry();
});
document.getElementById('overtemperature').addEventListener('click', () => {
  fault = 'overtemperature';
  updateTelemetry();
});
document.getElementById('clear-fault').addEventListener('click', () => {
  fault = null;
  updateTelemetry();
});

document.querySelectorAll('[data-frame]').forEach((button) => {
  button.addEventListener('click', () => {
    document.querySelectorAll('[data-frame]').forEach((item) => item.classList.remove('active'));
    button.classList.add('active');
    loadFrame(button.dataset.frame);
  });
});

window.addEventListener('resize', renderWires);
setInterval(() => {
  if (!fault) battery = Math.max(0, battery - 0.001);
  updateTelemetry();
}, 1000);

modules = initialModules();
wires = initialWires();
renderModules();
updateTelemetry();
setTool('select');
loadFrame('menu');
